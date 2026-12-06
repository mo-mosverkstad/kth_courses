// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 25: Big Data Technologies Based on MapReduce and Hadoop
//
// Implemented algorithms:
//   - MapReduce programming model map[K1,V1] : List[K2,V2], reduce(K2, List[V2]) : List[K3,V3]
//     with a context used to emit pairs (context.out) (Section 25.2.2, pp. 918-920)
//                                       -> Context, MapReduceJob
//   - MapReduce execution overview (Figure 25.1, p. 919) and runtime (Section 25.4.1,
//     pp. 927-929): input splits, one map task per split, R reduce tasks, Partitioner
//     (default hash(key) mod R), sort on key with an optional secondary value Comparator,
//     optional Combiner applied per mapper, one sorted local file per reducer, Copy phase,
//     merge, Reduce phase, one output file per reducer; map-only jobs (R = 0, p. 920)
//                                       -> MapReduceJob::run / make_input_splits /
//                                          default_partition / merge_output_files
//   - Fault tolerance (p. 928): failed task attempts are rescheduled; a failed TaskTracker's
//     completed map tasks are re-executed; each attempt writes to a private task directory
//     and only the first completion of a task is kept; deterministic map/reduce give the
//     same output as a nonfaulting run
//                                       -> MapReduceJob::inject_map_task_failure /
//                                          inject_reduce_task_failure /
//                                          inject_task_tracker_failure / set_speculative_execution
//   - Book examples (pp. 918-920, 932): word count, distributed grep (map-only),
//     reverse Web-link graph, inverted index; the Pig Latin / SQL GROUP BY example
//     (average pagerank per category, WHERE ... HAVING COUNT(*) > n)
//                                       -> BookExamples::word_count / distributed_grep /
//                                          reverse_web_link_graph / inverted_index /
//                                          group_by_average_pagerank
//   - Joins in MapReduce (Section 25.4.2, pp. 930-931), each checked against
//     JoinStrategies::nested_loop_join / nested_loop_multiway_join:
//       Sort-Merge Join (tagged rows, smaller table tag 0)  -> JoinStrategies::sort_merge_join
//       Map-Side Hash Join                                  -> JoinStrategies::map_side_hash_join
//       Partition Join (p files, (value B) mod p = i, one partition count a multiple of
//       the other)                     -> JoinStrategies::partition_join / partition_join_pairs
//       Bucket Join                                         -> JoinStrategies::bucket_join
//       N-Way Map-Side Join (fact + dimension tables)       -> JoinStrategies::n_way_map_side_join
//       Simple N-Way Join (generalized sort-merge)          -> JoinStrategies::simple_n_way_join
//     Partitioning a relation into p files / Hive buckets (pp. 930, 934)
//                                       -> JoinStrategies::partition_relation / is_partitioned_on
//   - HDFS (Section 25.3, pp. 921-925): file split into blocks; NameNode namespace
//     (i-nodes) and block-location map built from DataNode block reports; network
//     distance 0 / 2 / 4; default block placement (first replica on the writer's node,
//     others on other racks with cross-rack travel minimized); reads ordered by distance;
//     append-only files; replica management with a replication priority queue and
//     removal of over-replicated replicas; NameNode RAM estimate (200 bytes per block and
//     per i-node, p. 925)
//                                       -> HdfsCluster::split_into_blocks / block_count /
//                                          create / append / choose_targets / distance /
//                                          get_block_locations / block_report /
//                                          restart_name_node / fail_data_node /
//                                          recover_data_node / process_replication_queue /
//                                          name_node_memory_bytes
// Hadoop v1 (JobTracker/TaskTracker) vs. YARN (ResourceManager, ApplicationMaster,
// NodeManager, containers; Section 25.5, pp. 936-943) is architecture only and is not
// modelled; the TaskTracker numbering used for fault injection follows Hadoop v1 terms.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace dbbook {
namespace mapreduce {

// 64-bit FNV-1a: deterministic hash used by the default Partitioner.
inline std::uint64_t fnv1a(const std::string& s) {
    std::uint64_t h = 14695981039346656037ULL;  // offset basis
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h;
}

inline std::uint64_t hash_key(const std::string& s) { return fnv1a(s); }

template <class T, typename std::enable_if<std::is_integral<T>::value, int>::type = 0>
inline std::uint64_t hash_key(T v) { return fnv1a(std::to_string(v)); }

template <class A, class B>
inline std::uint64_t hash_key(const std::pair<A, B>& p) {
    return (hash_key(p.first) * 1099511628211ULL) ^ hash_key(p.second);
}

// The context through which map, combine and reduce functions emit pairs (p. 920).
template <class K, class V>
class Context {
public:
    void out(const K& k, const V& v) { rows_.emplace_back(k, v); }
    const std::vector<std::pair<K, V>>& rows() const { return rows_; }
    std::vector<std::pair<K, V>>& rows() { return rows_; }

private:
    std::vector<std::pair<K, V>> rows_;
};

// Thrown inside a task attempt to simulate a runtime exception / crashed JVM (p. 928).
struct TaskFailure : std::runtime_error {
    explicit TaskFailure(const std::string& what) : std::runtime_error(what) {}
};

// Job counters (status reported back to the client, p. 920). Record counters only count
// committed task attempts.
struct JobCounters {
    std::size_t map_tasks = 0;
    std::size_t reduce_tasks = 0;
    std::size_t map_attempts = 0;
    std::size_t reduce_attempts = 0;
    std::size_t failed_task_attempts = 0;
    std::size_t rescheduled_map_tasks = 0;        // re-executed after a TaskTracker failure
    std::size_t duplicate_completions_ignored = 0;
    std::size_t map_input_records = 0;
    std::size_t map_output_records = 0;
    std::size_t combine_input_records = 0;
    std::size_t combine_output_records = 0;
    std::size_t shuffled_records = 0;             // rows copied from mappers to reducers
    std::size_t reduce_input_groups = 0;
    std::size_t reduce_output_records = 0;
};

// ---------------------------------------------------------------------------------------
// A MapReduce job and its single-process runtime (Figure 25.1, p. 919; Section 25.4.1,
// pp. 927-929). K2 needs operator<; the default Partitioner needs hash_key(K2).
// ---------------------------------------------------------------------------------------
template <class K1, class V1, class K2, class V2, class K3, class V3>
class MapReduceJob {
public:
    using Input = std::pair<K1, V1>;
    using Split = std::vector<Input>;
    using Intermediate = std::pair<K2, V2>;
    using Output = std::pair<K3, V3>;
    using OutputFile = std::vector<Output>;
    using MapFunction = std::function<void(const K1&, const V1&, Context<K2, V2>&)>;
    using ReduceFunction = std::function<void(const K2&, const std::vector<V2>&, Context<K3, V3>&)>;
    using CombinerFunction = std::function<void(const K2&, const std::vector<V2>&, Context<K2, V2>&)>;
    using Partitioner = std::function<std::size_t(const K2&, std::size_t)>;
    using ValueComparator = std::function<bool(const V2&, const V2&)>;

    struct Result {
        std::vector<OutputFile> output_files;  // one per reducer (one per mapper if R = 0)
        JobCounters counters;
    };

    // R = number of reduce tasks (the Reduce-side parallelism, p. 921); R = 0 is a map-only job.
    MapReduceJob(MapFunction map, ReduceFunction reduce, std::size_t R = 1)
        : map_(std::move(map)), reduce_(std::move(reduce)), R_(R), partition_(&MapReduceJob::default_partition) {}

    MapReduceJob& set_combiner(CombinerFunction c) { combiner_ = std::move(c); return *this; }
    MapReduceJob& set_partitioner(Partitioner p) { partition_ = std::move(p); return *this; }
    // Secondary sort: rows with the same key are ordered by this Comparator (p. 929).
    MapReduceJob& set_value_comparator(ValueComparator c) { value_less_ = std::move(c); return *this; }
    MapReduceJob& set_num_reduce_tasks(std::size_t R) { R_ = R; return *this; }
    MapReduceJob& set_num_task_trackers(std::size_t w) { trackers_ = w == 0 ? 1 : w; return *this; }
    MapReduceJob& set_max_attempts(std::size_t a) { max_attempts_ = a == 0 ? 1 : a; return *this; }

    // Fault injection (p. 928). The first `attempts` attempts of the task fail halfway.
    MapReduceJob& inject_map_task_failure(std::size_t task, std::size_t attempts = 1) {
        map_failures_[task] = attempts;
        return *this;
    }
    MapReduceJob& inject_reduce_task_failure(std::size_t task, std::size_t attempts = 1) {
        reduce_failures_[task] = attempts;
        return *this;
    }
    // TaskTracker `tracker` crashes after the map phase: its completed map outputs (on its
    // local disk) are lost and those map tasks are rescheduled on other TaskTrackers.
    MapReduceJob& inject_task_tracker_failure(std::size_t tracker) {
        failed_tracker_ = tracker;
        has_failed_tracker_ = true;
        return *this;
    }
    // Every task is executed twice; the JobTracker ignores all but the first completion.
    MapReduceJob& set_speculative_execution(bool on) { speculative_ = on; return *this; }

    std::size_t num_reduce_tasks() const { return R_; }

    // Default Partitioner: hash(key) mod R.
    static std::size_t default_partition(const K2& key, std::size_t R) {
        return static_cast<std::size_t>(hash_key(key) % R);
    }

    // Cuts the input into M contiguous InputSplits of nearly equal size (the first
    // splits get one extra record when the sizes do not divide evenly).
    static std::vector<Split> make_input_splits(const std::vector<Input>& records, std::size_t M) {
        if (M == 0) M = 1;
        std::vector<Split> splits(M);
        const std::size_t base = records.size() / M, extra = records.size() % M;
        std::size_t pos = 0;
        for (std::size_t i = 0; i < M; ++i) {
            std::size_t len = base + (i < extra ? 1 : 0);
            splits[i].assign(records.begin() + static_cast<std::ptrdiff_t>(pos),
                             records.begin() + static_cast<std::ptrdiff_t>(pos + len));
            pos += len;
        }
        return splits;
    }

    // Concatenates the output files and sorts by key (stable), for comparing runs with
    // different numbers of reducers. Needs operator< on K3.
    static std::vector<Output> merge_output_files(const std::vector<OutputFile>& files) {
        std::vector<Output> all;
        for (const auto& f : files) all.insert(all.end(), f.begin(), f.end());
        std::stable_sort(all.begin(), all.end(), [](const Output& a, const Output& b) { return a.first < b.first; });
        return all;
    }

    // Job submission -> initialization (one map task per split, R reduce tasks) -> task
    // assignment -> execution -> completion (p. 927).
    Result run(const std::vector<Split>& splits) const {
        Result res;
        JobCounters& c = res.counters;
        const std::size_t M = splits.size();
        c.map_tasks = M;
        c.reduce_tasks = R_;

        std::vector<MapOutput> committed(M);
        std::vector<bool> done(M, false);
        std::vector<std::size_t> tracker_of(M, 0);
        std::set<std::size_t> dead_trackers;

        auto live_tracker = [&](std::size_t preferred) {
            for (std::size_t s = 0; s < trackers_; ++s) {
                std::size_t t = (preferred + s) % trackers_;
                if (!dead_trackers.count(t)) return t;
            }
            throw std::runtime_error("MapReduce: no live TaskTracker");
        };

        auto execute_map = [&](std::size_t i) {
            std::size_t attempt = 0;
            for (;;) {
                ++c.map_attempts;
                const bool fail = attempt < injected(map_failures_, i);
                try {
                    MapOutput out = run_map_attempt(splits[i], fail);
                    commit(committed, done, i, std::move(out), c);
                    break;
                } catch (const TaskFailure&) {
                    // Attempt output stays in its private task directory and is discarded;
                    // the JobTracker reschedules the task.
                    ++c.failed_task_attempts;
                    if (++attempt >= max_attempts_) throw std::runtime_error("MapReduce: map task failed too often");
                }
            }
            if (speculative_) {
                ++c.map_attempts;
                commit(committed, done, i, run_map_attempt(splits[i], false), c);
            }
        };

        // Map phase.
        for (std::size_t i = 0; i < M; ++i) {
            tracker_of[i] = live_tracker(i % trackers_);
            execute_map(i);
        }

        // TaskTracker failure: completed map tasks on it are put back on the queue (p. 928).
        if (has_failed_tracker_ && failed_tracker_ < trackers_) {
            dead_trackers.insert(failed_tracker_);
            for (std::size_t i = 0; i < M; ++i) {
                if (tracker_of[i] != failed_tracker_) continue;
                done[i] = false;
                committed[i] = MapOutput{};
                tracker_of[i] = live_tracker(failed_tracker_ + 1);
                ++c.rescheduled_map_tasks;
                execute_map(i);
            }
        }

        for (std::size_t i = 0; i < M; ++i) {
            c.map_input_records += splits[i].size();
            c.map_output_records += committed[i].output_records;
            c.combine_input_records += committed[i].combine_input;
            c.combine_output_records += committed[i].combine_output;
        }

        // Map-only job: no shuffle, each mapper's output is a job output file (p. 920).
        if (R_ == 0) {
            if constexpr (std::is_same<K2, K3>::value && std::is_same<V2, V3>::value) {
                for (std::size_t i = 0; i < M; ++i) res.output_files.push_back(committed[i].partitions.at(0));
                for (const auto& f : res.output_files) c.reduce_output_records += f.size();
                return res;
            } else {
                throw std::logic_error("MapReduce: a map-only job needs map output types == job output types");
            }
        }

        // Reduce phase, one reduce task per partition.
        res.output_files.assign(R_, OutputFile{});
        std::vector<bool> reduce_done(R_, false);
        for (std::size_t r = 0; r < R_; ++r) {
            (void)live_tracker(r % trackers_);  // assignment; reducers run after any failure
            // Copy phase: pull partition r from every mapper.
            std::vector<Intermediate> input;
            for (std::size_t i = 0; i < M; ++i)
                input.insert(input.end(), committed[i].partitions[r].begin(), committed[i].partitions[r].end());
            c.shuffled_records += input.size();
            // Merge the sorted runs (stable sort keeps mapper order for equal rows).
            sort_run(input);

            std::size_t attempt = 0, groups = 0;
            for (;;) {
                ++c.reduce_attempts;
                const bool fail = attempt < injected(reduce_failures_, r);
                try {
                    OutputFile out = run_reduce_attempt(input, fail, groups);
                    commit_reduce(res.output_files, reduce_done, r, std::move(out), c);
                    break;
                } catch (const TaskFailure&) {
                    ++c.failed_task_attempts;
                    if (++attempt >= max_attempts_) throw std::runtime_error("MapReduce: reduce task failed too often");
                }
            }
            if (speculative_) {
                ++c.reduce_attempts;
                std::size_t g2 = 0;
                commit_reduce(res.output_files, reduce_done, r, run_reduce_attempt(input, false, g2), c);
            }
            c.reduce_input_groups += groups;
            c.reduce_output_records += res.output_files[r].size();
        }
        return res;
    }

private:
    struct MapOutput {
        std::vector<std::vector<Intermediate>> partitions;  // one sorted local file per reducer
        std::size_t output_records = 0;
        std::size_t combine_input = 0;
        std::size_t combine_output = 0;
    };

    MapFunction map_;
    ReduceFunction reduce_;
    std::size_t R_;
    Partitioner partition_;
    CombinerFunction combiner_;
    ValueComparator value_less_;
    std::size_t trackers_ = 3;
    std::size_t max_attempts_ = 4;
    std::map<std::size_t, std::size_t> map_failures_;
    std::map<std::size_t, std::size_t> reduce_failures_;
    std::size_t failed_tracker_ = 0;
    bool has_failed_tracker_ = false;
    bool speculative_ = false;

    static std::size_t injected(const std::map<std::size_t, std::size_t>& m, std::size_t task) {
        auto it = m.find(task);
        return it == m.end() ? 0 : it->second;
    }

    static bool same_key(const K2& a, const K2& b) { return !(a < b) && !(b < a); }

    void sort_run(std::vector<Intermediate>& rows) const {
        std::stable_sort(rows.begin(), rows.end(), [this](const Intermediate& a, const Intermediate& b) {
            if (a.first < b.first) return true;
            if (b.first < a.first) return false;
            return value_less_ ? value_less_(a.second, b.second) : false;
        });
    }

    // Calls f(key, values) for each run of equal keys in a sorted vector.
    template <class F>
    static void for_each_group(const std::vector<Intermediate>& rows, F f) {
        std::size_t i = 0;
        while (i < rows.size()) {
            std::vector<V2> values;
            std::size_t j = i;
            while (j < rows.size() && same_key(rows[j].first, rows[i].first)) values.push_back(rows[j++].second);
            f(rows[i].first, values);
            i = j;
        }
    }

    // Map task attempt: map every record of the split, partition the buffered rows with
    // the Partitioner, sort each partition on the key, and apply the Combiner (p. 929).
    // The combiner is applied once per map task (Hadoop may apply it zero or more times).
    MapOutput run_map_attempt(const Split& split, bool fail) const {
        Context<K2, V2> ctx;
        const std::size_t fail_at = split.size() / 2;
        for (std::size_t j = 0; j < split.size(); ++j) {
            if (fail && j == fail_at) throw TaskFailure("map task attempt failed");
            map_(split[j].first, split[j].second, ctx);
        }
        if (fail) throw TaskFailure("map task attempt failed");
        MapOutput out;
        out.output_records = ctx.rows().size();
        if (R_ == 0) {
            out.partitions.push_back(std::move(ctx.rows()));
            return out;
        }
        out.partitions.assign(R_, std::vector<Intermediate>{});
        for (auto& kv : ctx.rows()) out.partitions[checked_partition(kv.first)].push_back(std::move(kv));
        for (std::size_t r = 0; r < R_; ++r) {
            std::vector<Intermediate>& part = out.partitions[r];
            sort_run(part);
            if (!combiner_) continue;
            out.combine_input += part.size();
            Context<K2, V2> cctx;
            for_each_group(part, [&](const K2& k, const std::vector<V2>& vs) { combiner_(k, vs, cctx); });
            for (const auto& kv : cctx.rows())
                if (checked_partition(kv.first) != r)
                    throw std::logic_error("MapReduce: combiner changed the partition of a key");
            part = std::move(cctx.rows());
            sort_run(part);
            out.combine_output += part.size();
        }
        return out;
    }

    std::size_t checked_partition(const K2& k) const {
        std::size_t r = partition_(k, R_);
        if (r >= R_) throw std::out_of_range("MapReduce: Partitioner returned a reducer >= R");
        return r;
    }

    // Reduce task attempt over its merged, sorted input; a failing attempt stops after
    // half of the key groups.
    OutputFile run_reduce_attempt(const std::vector<Intermediate>& input, bool fail, std::size_t& groups) const {
        Context<K3, V3> ctx;
        std::size_t total = 0;
        for (std::size_t i = 0; i < input.size(); ++i)
            if (i == 0 || !same_key(input[i].first, input[i - 1].first)) ++total;
        const std::size_t fail_at = total / 2;
        std::size_t g = 0;
        for_each_group(input, [&](const K2& k, const std::vector<V2>& vs) {
            if (fail && g == fail_at) throw TaskFailure("reduce task attempt failed");
            reduce_(k, vs, ctx);
            ++g;
        });
        if (fail) throw TaskFailure("reduce task attempt failed");
        groups = g;
        OutputFile out;
        for (auto& kv : ctx.rows()) out.push_back(Output(std::move(kv.first), std::move(kv.second)));
        return out;
    }

    // "If the JobTracker receives multiple completions for the same Task, it ignores all
    // but the first one" (p. 928).
    static void commit(std::vector<MapOutput>& committed, std::vector<bool>& done, std::size_t i, MapOutput out,
                       JobCounters& c) {
        if (done[i]) {
            ++c.duplicate_completions_ignored;
            return;
        }
        committed[i] = std::move(out);
        done[i] = true;
    }
    static void commit_reduce(std::vector<OutputFile>& files, std::vector<bool>& done, std::size_t r, OutputFile out,
                              JobCounters& c) {
        if (done[r]) {
            ++c.duplicate_completions_ignored;
            return;
        }
        files[r] = std::move(out);
        done[r] = true;
    }
};

// ---------------------------------------------------------------------------------------
// The book's example MapReduce programs (Section 25.2.2, pp. 918-920; Pig example p. 932).
// ---------------------------------------------------------------------------------------
class BookExamples {
public:
    // Word count (pp. 918-919): key = document name, value = text.
    using WordCountJob = MapReduceJob<std::string, std::string, std::string, long long, std::string, long long>;
    // Inverted index (p. 920): (word, list(document_id)).
    using InvertedIndexJob =
        MapReduceJob<std::string, std::string, std::string, std::string, std::string, std::vector<std::string>>;
    // Reverse Web-link graph (p. 920): input (source URL, space separated target URLs).
    using ReverseLinkJob = InvertedIndexJob;
    // Distributed grep (p. 920): input (line number, line), map-only.
    using GrepJob = MapReduceJob<long long, std::string, long long, std::string, long long, std::string>;
    // GROUP BY (p. 932): input (url, (category, pagerank)); intermediate (category, (sum, count)).
    using PageRankJob = MapReduceJob<std::string, std::pair<std::string, double>, std::string,
                                     std::pair<double, long long>, std::string, double>;

    // Words are maximal runs of non-whitespace characters (the book's split(value)).
    static std::vector<std::string> split_words(const std::string& text) {
        std::istringstream in(text);
        std::vector<std::string> words;
        std::string w;
        while (in >> w) words.push_back(w);
        return words;
    }

    // map: for each word w in value, Emitintermediate(w, 1); reduce: sum the counts.
    // The combiner is the same summation (a reduce operation on each mapper, p. 929).
    static WordCountJob word_count(std::size_t R, bool use_combiner) {
        auto sum = [](const std::string& key, const std::vector<long long>& values, auto& ctx) {
            long long c = 0;
            for (long long v : values) c += v;
            ctx.out(key, c);
        };
        WordCountJob job(
            [](const std::string&, const std::string& value, Context<std::string, long long>& ctx) {
                for (const std::string& w : split_words(value)) ctx.out(w, 1);
            },
            [sum](const std::string& k, const std::vector<long long>& vs, Context<std::string, long long>& ctx) {
                sum(k, vs, ctx);
            },
            R);
        if (use_combiner)
            job.set_combiner([sum](const std::string& k, const std::vector<long long>& vs,
                                   Context<std::string, long long>& ctx) { sum(k, vs, ctx); });
        return job;
    }

    // map emits (word, document_id); reduce sorts the document ids and emits
    // (word, list(document_id)). Duplicate ids are removed (a word occurring twice in a
    // document is indexed once; the book leaves this open).
    static InvertedIndexJob inverted_index(std::size_t R) {
        return InvertedIndexJob(
            [](const std::string& doc_id, const std::string& text, Context<std::string, std::string>& ctx) {
                for (const std::string& w : split_words(text)) ctx.out(w, doc_id);
            },
            [](const std::string& word, const std::vector<std::string>& ids,
               Context<std::string, std::vector<std::string>>& ctx) {
                std::vector<std::string> sorted(ids);
                std::sort(sorted.begin(), sorted.end());
                sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
                ctx.out(word, sorted);
            },
            R);
    }

    // map emits (target, source) for each link; reduce emits <target, list(source)>.
    // The source list is sorted so the output does not depend on the split layout.
    static ReverseLinkJob reverse_web_link_graph(std::size_t R) {
        return ReverseLinkJob(
            [](const std::string& source, const std::string& targets, Context<std::string, std::string>& ctx) {
                for (const std::string& t : split_words(targets)) ctx.out(t, source);
            },
            [](const std::string& target, const std::vector<std::string>& sources,
               Context<std::string, std::vector<std::string>>& ctx) {
                std::vector<std::string> sorted(sources);
                std::sort(sorted.begin(), sorted.end());
                ctx.out(target, sorted);
            },
            R);
    }

    // Map emits a line if it matches the pattern; map-only job (R = 0, no shuffle). The
    // reduce function would be the identity and is never called.
    static GrepJob distributed_grep(const std::string& pattern) {
        return GrepJob(
            [pattern](const long long& line_no, const std::string& line, Context<long long, std::string>& ctx) {
                if (line.find(pattern) != std::string::npos) ctx.out(line_no, line);
            },
            [](const long long& k, const std::vector<std::string>& vs, Context<long long, std::string>& ctx) {
                for (const auto& v : vs) ctx.out(k, v);
            },
            0);
    }

    // SELECT category, AVG(pagerank) FROM urls WHERE pagerank > min_pagerank
    // GROUP BY category HAVING COUNT(*) > min_count  (p. 932; the book uses 0.2 and 10**6).
    // Map = FILTER, emits (category, (pagerank, 1)); combiner adds partial (sum, count)
    // pairs; reduce = HAVING + AVG.
    static PageRankJob group_by_average_pagerank(double min_pagerank, long long min_count, std::size_t R,
                                                 bool use_combiner) {
        using Partial = std::pair<double, long long>;
        PageRankJob job(
            [min_pagerank](const std::string&, const std::pair<std::string, double>& row,
                           Context<std::string, Partial>& ctx) {
                if (row.second > min_pagerank) ctx.out(row.first, Partial(row.second, 1));
            },
            [min_count](const std::string& category, const std::vector<Partial>& vs, Context<std::string, double>& ctx) {
                Partial t(0.0, 0);
                for (const Partial& p : vs) { t.first += p.first; t.second += p.second; }
                if (t.second > min_count) ctx.out(category, t.first / static_cast<double>(t.second));
            },
            R);
        if (use_combiner)
            job.set_combiner([](const std::string& category, const std::vector<Partial>& vs,
                                Context<std::string, Partial>& ctx) {
                Partial t(0.0, 0);
                for (const Partial& p : vs) { t.first += p.first; t.second += p.second; }
                ctx.out(category, t);
            });
        return job;
    }
};

// ---------------------------------------------------------------------------------------
// Joins in MapReduce, Section 25.4.2 (pp. 930-931). The book joins R(A, B) with S(B, C);
// its text says "R.A = S.B" but every strategy partitions on B, so the condition used is
// R.B = S.B (an EQUIJOIN). Join columns are given as indexes; a joined row is the R row
// followed by the S row (followed by further relations for N-way joins).
// ---------------------------------------------------------------------------------------
class JoinStrategies {
public:
    using Tuple = std::vector<std::string>;

    struct Relation {
        std::string name;
        std::vector<Tuple> rows;
    };

    // A relation joined to the "fact"/large relation: fact[fact_column] = row[key_column].
    struct DimensionSpec {
        Relation relation;
        std::size_t fact_column;
        std::size_t key_column;
    };

    // A small relation and its join column (simple N-way join).
    struct JoinInput {
        Relation relation;
        std::size_t column;
    };

    // ---- reference results -----------------------------------------------------------

    static std::vector<Tuple> nested_loop_join(const Relation& R, std::size_t rc, const Relation& S, std::size_t sc) {
        check_column(R, rc);
        check_column(S, sc);
        std::vector<Tuple> out;
        for (const Tuple& r : R.rows)
            for (const Tuple& s : S.rows)
                if (r[rc] == s[sc]) out.push_back(concat(r, s));
        return out;
    }

    // fact row joined with one matching row of every other relation (all combinations).
    static std::vector<Tuple> nested_loop_multiway_join(const Relation& fact, const std::vector<DimensionSpec>& others) {
        for (const auto& d : others) {
            check_column(fact, d.fact_column);
            check_column(d.relation, d.key_column);
        }
        std::vector<Tuple> out;
        for (const Tuple& f : fact.rows) {
            std::vector<std::vector<Tuple>> matches;
            for (const auto& d : others) {
                std::vector<Tuple> m;
                for (const Tuple& s : d.relation.rows)
                    if (s[d.key_column] == f[d.fact_column]) m.push_back(s);
                matches.push_back(m);
            }
            cross_product(f, matches, out);
        }
        return out;
    }

    // Order-independent printable form of a join result (sorted rows, '|' between fields).
    static std::string canonical(const std::vector<Tuple>& rows) {
        std::vector<std::string> lines;
        for (const Tuple& t : rows) {
            std::string l;
            for (std::size_t i = 0; i < t.size(); ++i) l += (i ? "|" : "") + t[i];
            lines.push_back(l);
        }
        std::sort(lines.begin(), lines.end());
        std::string s;
        for (const auto& l : lines) s += l + "\n";
        return s;
    }

    // ---- partitioning ----------------------------------------------------------------

    // "(Value B) mod p = i" (p. 930): the value of B when it is a decimal integer, otherwise
    // its FNV-1a hash (the book only shows numeric B).
    static std::uint64_t partition_value(const std::string& b) {
        bool numeric = !b.empty() && b.size() <= 18 &&
                       std::all_of(b.begin(), b.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
        return numeric ? std::stoull(b) : fnv1a(b);
    }
    static std::size_t partition_of(const std::string& b, std::size_t p) {
        return static_cast<std::size_t>(partition_value(b) % p);
    }

    // Stores a relation as p files, file i holding the rows with (value B) mod p = i
    // (p. 930); also how Hive buckets a table on a column (p. 934).
    static std::vector<Relation> partition_relation(const Relation& rel, std::size_t col, std::size_t p) {
        check_column(rel, col);
        if (p == 0) throw std::invalid_argument("partition_relation: p must be > 0");
        std::vector<Relation> parts(p);
        for (std::size_t i = 0; i < p; ++i) parts[i].name = rel.name + "_" + std::to_string(i);
        for (const Tuple& t : rel.rows) parts[partition_of(t[col], p)].rows.push_back(t);
        return parts;
    }

    static bool is_partitioned_on(const std::vector<Relation>& parts, std::size_t col) {
        if (parts.empty()) return false;
        for (std::size_t i = 0; i < parts.size(); ++i)
            for (const Tuple& t : parts[i].rows)
                if (col >= t.size() || partition_of(t[col], parts.size()) != i) return false;
        return true;
    }

    // Which S partitions partition i of R must be joined with when one partition count is
    // a multiple of the other (p. 931). 0-based: the book's "partition 1 of A joins
    // partitions 1 and 3 of B" for 2 and 4 partitions is {0 -> {0, 2}, 1 -> {1, 3}} here.
    static std::vector<std::vector<std::size_t>> partition_join_pairs(std::size_t pR, std::size_t pS) {
        check_multiple(pR, pS);
        std::vector<std::vector<std::size_t>> pairs(pR);
        for (std::size_t i = 0; i < pR; ++i)
            for (std::size_t j = 0; j < pS; ++j)
                if ((pS >= pR ? j % pR == i : i % pS == j)) pairs[i].push_back(j);
        return pairs;
    }

    // ---- join strategies ---------------------------------------------------------------

    // Sort-Merge Join (p. 930): mappers read blocks of both tables and emit
    // (B, (tag, row)); the shuffle hash-partitions on B and the custom sort orders rows
    // with the same B by tag, smaller table tag 0 first. The reducer buffers the tag-0
    // rows and forms the cross product with each tag-1 row. (The book puts the tag in the
    // key; here it is in the value with a secondary sort, equivalent with partitioning
    // and grouping on B only.)
    static std::vector<Tuple> sort_merge_join(const Relation& R, std::size_t rc, const Relation& S, std::size_t sc,
                                              std::size_t num_reducers = 3, std::size_t splits_per_relation = 2,
                                              JobCounters* counters = nullptr) {
        check_column(R, rc);
        check_column(S, sc);
        using Tagged = std::pair<int, Tuple>;
        using Job = MapReduceJob<int, Tuple, std::string, Tagged, std::string, Tuple>;
        const bool r_small = R.rows.size() <= S.rows.size();
        const Relation& small = r_small ? R : S;
        const Relation& large = r_small ? S : R;
        const std::size_t small_col = r_small ? rc : sc, large_col = r_small ? sc : rc;

        Job job(
            [small_col, large_col](const int& tag, const Tuple& t, Context<std::string, Tagged>& ctx) {
                ctx.out(t[tag == 0 ? small_col : large_col], Tagged(tag, t));
            },
            [r_small](const std::string& b, const std::vector<Tagged>& values, Context<std::string, Tuple>& ctx) {
                std::vector<Tuple> buffer;
                bool seen_large = false;
                for (const Tagged& v : values) {
                    if (v.first == 0) {
                        if (seen_large) throw std::logic_error("sort_merge_join: tag order violated");
                        buffer.push_back(v.second);
                    } else {
                        seen_large = true;
                        for (const Tuple& s : buffer) ctx.out(b, r_small ? concat(s, v.second) : concat(v.second, s));
                    }
                }
            },
            num_reducers == 0 ? 1 : num_reducers);
        job.set_value_comparator([](const Tagged& a, const Tagged& b) { return a.first < b.first; });

        std::vector<Job::Split> splits;
        append_splits<Job>(splits, small, 0, splits_per_relation);
        append_splits<Job>(splits, large, 1, splits_per_relation);
        auto res = job.run(splits);
        if (counters) *counters = res.counters;
        return collect(res.output_files);
    }

    // Map-Side Hash Join (p. 930): precondition: the smaller of R and S has at most
    // memory_rows rows (fits in each task's memory). Map-only job over the large table's
    // splits; every map task probes an in-memory hash map on B of the small table (built
    // once here and shared read-only by the simulated tasks).
    static std::vector<Tuple> map_side_hash_join(const Relation& R, std::size_t rc, const Relation& S, std::size_t sc,
                                                 std::size_t memory_rows, std::size_t num_splits = 3,
                                                 JobCounters* counters = nullptr) {
        check_column(R, rc);
        check_column(S, sc);
        const bool r_small = R.rows.size() < S.rows.size();
        const Relation& small = r_small ? R : S;
        const Relation& large = r_small ? S : R;
        const std::size_t small_col = r_small ? rc : sc, large_col = r_small ? sc : rc;
        if (small.rows.size() > memory_rows)
            throw std::invalid_argument("map_side_hash_join: small table does not fit in memory");
        const HashTable table = build_hash(small, small_col);
        return run_map_only(large, num_splits, counters, [&](const Tuple& t, Context<std::string, Tuple>& ctx) {
            auto it = table.find(t[large_col]);
            if (it == table.end()) return;
            for (const Tuple& s : it->second) ctx.out(t[large_col], r_small ? concat(s, t) : concat(t, s));
        });
    }

    // Partition Join (pp. 930-931): preconditions: R and S are each stored as files with
    // file i holding the rows with (value B) mod p = i, and one partition count is a
    // multiple of the other. The mapper for file j of the side with more files (the
    // larger table if equal) reads only the matching file j mod p of the other side.
    static std::vector<Tuple> partition_join(const std::vector<Relation>& R_parts, std::size_t rc,
                                             const std::vector<Relation>& S_parts, std::size_t sc,
                                             JobCounters* counters = nullptr) {
        if (!is_partitioned_on(R_parts, rc) || !is_partitioned_on(S_parts, sc))
            throw std::invalid_argument("partition_join: inputs are not partitioned on the join key");
        check_multiple(R_parts.size(), S_parts.size());
        std::size_t r_rows = 0, s_rows = 0;
        for (const auto& p : R_parts) r_rows += p.rows.size();
        for (const auto& p : S_parts) s_rows += p.rows.size();
        const bool map_over_r = R_parts.size() > S_parts.size() || (R_parts.size() == S_parts.size() && r_rows >= s_rows);
        const std::vector<Relation>& fine = map_over_r ? R_parts : S_parts;
        const std::vector<Relation>& coarse = map_over_r ? S_parts : R_parts;
        const std::size_t fine_col = map_over_r ? rc : sc, coarse_col = map_over_r ? sc : rc;
        std::vector<HashTable> tables;
        for (const Relation& p : coarse) tables.push_back(build_hash(p, coarse_col));

        using Job = MapReduceJob<std::size_t, Tuple, std::string, Tuple, std::string, Tuple>;
        Job job(
            [&](const std::size_t& file, const Tuple& t, Context<std::string, Tuple>& ctx) {
                const HashTable& table = tables[file % coarse.size()];
                auto it = table.find(t[fine_col]);
                if (it == table.end()) return;
                for (const Tuple& o : it->second) ctx.out(t[fine_col], map_over_r ? concat(t, o) : concat(o, t));
            },
            [](const std::string&, const std::vector<Tuple>&, Context<std::string, Tuple>&) {}, 0);
        std::vector<Job::Split> splits(fine.size());
        for (std::size_t i = 0; i < fine.size(); ++i)
            for (const Tuple& t : fine[i].rows) splits[i].emplace_back(i, t);
        auto res = job.run(splits);
        if (counters) *counters = res.counters;
        return collect(res.output_files);
    }

    // Bucket Join (p. 931): only the right relation S is partitioned (into buckets on B);
    // preconditions: S is partitioned on its join column and every bucket fits in memory.
    // Mappers run on splits of the left relation R and map-join each row against the
    // bucket its B value belongs to.
    static std::vector<Tuple> bucket_join(const Relation& R, std::size_t rc, const std::vector<Relation>& S_buckets,
                                          std::size_t sc, std::size_t memory_rows, std::size_t num_splits = 3,
                                          JobCounters* counters = nullptr) {
        check_column(R, rc);
        if (!is_partitioned_on(S_buckets, sc))
            throw std::invalid_argument("bucket_join: right relation is not partitioned on the join key");
        for (const Relation& b : S_buckets)
            if (b.rows.size() > memory_rows) throw std::invalid_argument("bucket_join: a bucket does not fit in memory");
        std::vector<HashTable> tables;
        for (const Relation& b : S_buckets) tables.push_back(build_hash(b, sc));
        const std::size_t p = S_buckets.size();
        return run_map_only(R, num_splits, counters, [&](const Tuple& t, Context<std::string, Tuple>& ctx) {
            const HashTable& table = tables[partition_of(t[rc], p)];
            auto it = table.find(t[rc]);
            if (it == table.end()) return;
            for (const Tuple& s : it->second) ctx.out(t[rc], concat(t, s));
        });
    }

    // N-Way Map-Side Join (p. 931), e.g. R(A, B, C, D) with S(B, E) and T(C, F):
    // precondition: all dimension tables together fit in memory (memory_rows rows).
    // Map-only job over the fact table; each fact row is hash joined with every dimension.
    static std::vector<Tuple> n_way_map_side_join(const Relation& fact, const std::vector<DimensionSpec>& dims,
                                                  std::size_t memory_rows, std::size_t num_splits = 3,
                                                  JobCounters* counters = nullptr) {
        std::size_t total = 0;
        for (const auto& d : dims) {
            check_column(fact, d.fact_column);
            check_column(d.relation, d.key_column);
            total += d.relation.rows.size();
        }
        if (total > memory_rows) throw std::invalid_argument("n_way_map_side_join: dimension tables do not fit in memory");
        std::vector<HashTable> tables;
        for (const auto& d : dims) tables.push_back(build_hash(d.relation, d.key_column));
        return run_map_only(fact, num_splits, counters, [&](const Tuple& f, Context<std::string, Tuple>& ctx) {
            std::vector<std::vector<Tuple>> matches;
            for (std::size_t k = 0; k < dims.size(); ++k) {
                auto it = tables[k].find(f[dims[k].fact_column]);
                if (it == tables[k].end()) return;
                matches.push_back(it->second);
            }
            std::vector<Tuple> rows;
            cross_product(f, matches, rows);
            for (const Tuple& r : rows) ctx.out(std::string(), r);
        });
    }

    // Simple N-Way Join (p. 931), e.g. R(A, B), S(B, C), T(B, D) on the same B: a
    // generalized sort-merge join where the small tables get tags 0..n-1 and the large
    // table R the largest tag n, so a reducer receives S rows, then T rows, then R rows.
    // Precondition (checked in the reducer): for each B value the small tables' rows fit
    // in memory (at most memory_rows rows); otherwise std::length_error.
    static std::vector<Tuple> simple_n_way_join(const Relation& R, std::size_t rc, const std::vector<JoinInput>& small,
                                                std::size_t memory_rows, std::size_t num_reducers = 3,
                                                std::size_t splits_per_relation = 2, JobCounters* counters = nullptr) {
        check_column(R, rc);
        for (const auto& s : small) check_column(s.relation, s.column);
        using Tagged = std::pair<int, Tuple>;
        using Job = MapReduceJob<int, Tuple, std::string, Tagged, std::string, Tuple>;
        const int large_tag = static_cast<int>(small.size());
        std::vector<std::size_t> cols;
        for (const auto& s : small) cols.push_back(s.column);
        cols.push_back(rc);

        Job job(
            [&cols](const int& tag, const Tuple& t, Context<std::string, Tagged>& ctx) {
                ctx.out(t[cols[static_cast<std::size_t>(tag)]], Tagged(tag, t));
            },
            [large_tag, memory_rows](const std::string& b, const std::vector<Tagged>& values,
                                     Context<std::string, Tuple>& ctx) {
                std::vector<std::vector<Tuple>> cache(static_cast<std::size_t>(large_tag));
                std::size_t cached = 0;
                for (const Tagged& v : values) {
                    if (v.first < large_tag) {
                        if (++cached > memory_rows)
                            throw std::length_error("simple_n_way_join: small-table rows for a key exceed memory");
                        cache[static_cast<std::size_t>(v.first)].push_back(v.second);
                    } else {
                        std::vector<Tuple> rows;
                        cross_product(v.second, cache, rows);
                        for (const Tuple& r : rows) ctx.out(b, r);
                    }
                }
            },
            num_reducers == 0 ? 1 : num_reducers);
        job.set_value_comparator([](const Tagged& a, const Tagged& b) { return a.first < b.first; });

        std::vector<Job::Split> splits;
        for (std::size_t k = 0; k < small.size(); ++k)
            append_splits<Job>(splits, small[k].relation, static_cast<int>(k), splits_per_relation);
        append_splits<Job>(splits, R, large_tag, splits_per_relation);
        auto res = job.run(splits);
        if (counters) *counters = res.counters;
        return collect(res.output_files);
    }

private:
    using HashTable = std::map<std::string, std::vector<Tuple>>;  // ordered: deterministic

    static Tuple concat(const Tuple& a, const Tuple& b) {
        Tuple t(a);
        t.insert(t.end(), b.begin(), b.end());
        return t;
    }

    static void check_column(const Relation& rel, std::size_t col) {
        for (const Tuple& t : rel.rows)
            if (col >= t.size()) throw std::invalid_argument("join column out of range in " + rel.name);
    }

    static void check_multiple(std::size_t a, std::size_t b) {
        if (a == 0 || b == 0 || (std::max(a, b) % std::min(a, b)) != 0)
            throw std::invalid_argument("partition counts must be multiples of each other");
    }

    static HashTable build_hash(const Relation& rel, std::size_t col) {
        HashTable h;
        for (const Tuple& t : rel.rows) h[t[col]].push_back(t);
        return h;
    }

    // base ++ one row from each list, for all combinations (none if a list is empty).
    static void cross_product(const Tuple& base, const std::vector<std::vector<Tuple>>& lists, std::vector<Tuple>& out) {
        std::vector<Tuple> acc{base};
        for (const auto& list : lists) {
            std::vector<Tuple> next;
            for (const Tuple& a : acc)
                for (const Tuple& b : list) next.push_back(concat(a, b));
            acc.swap(next);
        }
        out.insert(out.end(), acc.begin(), acc.end());
    }

    template <class Job>
    static void append_splits(std::vector<typename Job::Split>& splits, const Relation& rel, int tag, std::size_t n) {
        std::vector<typename Job::Input> records;
        for (const Tuple& t : rel.rows) records.emplace_back(tag, t);
        for (auto& s : Job::make_input_splits(records, n == 0 ? 1 : n)) splits.push_back(std::move(s));
    }

    template <class Probe>
    static std::vector<Tuple> run_map_only(const Relation& rel, std::size_t num_splits, JobCounters* counters,
                                           Probe probe) {
        using Job = MapReduceJob<std::size_t, Tuple, std::string, Tuple, std::string, Tuple>;
        Job job([&probe](const std::size_t&, const Tuple& t, Context<std::string, Tuple>& ctx) { probe(t, ctx); },
                [](const std::string&, const std::vector<Tuple>&, Context<std::string, Tuple>&) {}, 0);
        std::vector<Job::Input> records;
        for (const Tuple& t : rel.rows) records.emplace_back(0, t);
        auto res = job.run(Job::make_input_splits(records, num_splits));
        if (counters) *counters = res.counters;
        return collect(res.output_files);
    }

    template <class Files>
    static std::vector<Tuple> collect(const Files& files) {
        std::vector<Tuple> out;
        for (const auto& f : files)
            for (const auto& kv : f) out.push_back(kv.second);
        return out;
    }
};

// ---------------------------------------------------------------------------------------
// HDFS, Section 25.3 (pp. 921-925): a small model of one NameNode and its DataNodes.
// ---------------------------------------------------------------------------------------
class HdfsCluster {
public:
    using BlockId = std::uint64_t;

    struct BlockLocation {
        BlockId id;
        std::uint64_t offset;
        std::uint64_t length;
        std::vector<std::string> hosts;  // ascending distance from the client
    };

    // (block id, generation stamp, length) entries of a DataNode's Block Report (p. 923).
    struct BlockReportEntry {
        BlockId id;
        std::uint64_t generation_stamp;
        std::uint64_t length;
    };

    explicit HdfsCluster(std::uint64_t block_size = 64ULL * 1024 * 1024, std::size_t default_replication = 3)
        : block_size_(block_size == 0 ? 1 : block_size), default_replication_(default_replication == 0 ? 1 : default_replication) {}

    std::uint64_t block_size() const { return block_size_; }

    std::size_t add_data_node(const std::string& name, const std::string& rack) {
        if (index_of(name) != npos()) throw std::invalid_argument("add_data_node: duplicate name");
        nodes_.push_back(DataNode{name, rack, true, {}});
        return nodes_.size() - 1;
    }

    // A file consists of blocks (p. 924): full blocks plus one partial last block.
    static std::vector<std::uint64_t> split_into_blocks(std::uint64_t file_size, std::uint64_t block_size) {
        std::vector<std::uint64_t> blocks;
        if (block_size == 0) throw std::invalid_argument("split_into_blocks: block size 0");
        for (std::uint64_t left = file_size; left > 0; left -= std::min(left, block_size))
            blocks.push_back(std::min(left, block_size));
        return blocks;
    }
    static std::uint64_t block_count(std::uint64_t file_size, std::uint64_t block_size) {
        return (file_size + block_size - 1) / block_size;
    }

    // NameNode RAM (p. 925): about 200 bytes per block and 200 bytes per i-node.
    static std::uint64_t name_node_memory_bytes(std::uint64_t files, std::uint64_t blocks) {
        return 200 * files + 200 * blocks;
    }

    // Network distance (p. 924): same node 0, same rack 2, different racks 4. A client that
    // is not a DataNode is treated as off-rack (distance 4).
    int distance(const std::string& a, const std::string& b) const {
        std::size_t ia = index_of(a), ib = index_of(b);
        if (ia == npos() || ib == npos()) return 4;
        if (ia == ib) return 0;
        return nodes_[ia].rack == nodes_[ib].rack ? 2 : 4;
    }

    // Default block placement (pp. 923-924): the first copy is written to the client's own
    // node; the second goes to a different rack; the third to another node on the second
    // copy's rack, so only one cross-rack transfer is made ("travel across racks is
    // minimized"); further copies prefer racks without a copy. Among equal candidates the
    // DataNode holding the fewest blocks is chosen, ties broken by registration order
    // (simplest deterministic choice; the book leaves this open).
    std::vector<std::string> choose_targets(const std::string& writer, std::size_t replication) const {
        std::vector<std::size_t> chosen = choose_target_indexes(writer, replication, {});
        std::vector<std::string> out;
        for (std::size_t i : chosen) out.push_back(nodes_[i].name);
        return out;
    }

    // Creates a file of `size` bytes written by client `writer` (single writer, p. 924).
    void create(const std::string& path, std::uint64_t size, const std::string& writer, std::size_t replication = 0) {
        if (inodes_.count(path)) throw std::invalid_argument("create: file exists");
        INode in{path, 0, replication == 0 ? default_replication_ : replication, {}, writer};
        inodes_[path] = in;
        append(path, size);
    }

    // Files cannot be updated, only appended (p. 924): fill the last block, then add blocks.
    void append(const std::string& path, std::uint64_t bytes) {
        INode& in = inode(path);
        if (bytes > 0 && !in.blocks.empty()) {
            BlockInfo& last = blocks_.at(in.blocks.back());
            std::uint64_t room = block_size_ - last.length;
            std::uint64_t add = std::min(room, bytes);
            if (add > 0) {
                last.length += add;
                ++last.generation_stamp;  // the block changed
                for (std::size_t n : block_map_[last.id]) nodes_[n].blocks[last.id] = last;
                bytes -= add;
                in.size += add;
            }
        }
        for (std::uint64_t len : split_into_blocks(bytes, block_size_)) {
            BlockInfo b{next_block_id_++, len, 1, in.replication};
            std::vector<std::size_t> targets = choose_target_indexes(in.writer, in.replication, {});
            if (targets.empty()) throw std::runtime_error("append: no live DataNodes");
            blocks_[b.id] = b;
            // The write pipeline stores the block on every target; the NameNode records the
            // locations as the DataNodes acknowledge them.
            for (std::size_t n : targets) {
                nodes_[n].blocks[b.id] = b;
                block_map_[b.id].push_back(n);
            }
            in.blocks.push_back(b.id);
            in.size += len;
        }
    }

    std::uint64_t file_size(const std::string& path) const { return inode(path).size; }
    std::vector<BlockId> file_blocks(const std::string& path) const { return inode(path).blocks; }
    std::uint64_t block_length(BlockId id) const { return blocks_.at(id).length; }
    std::string rack_of(const std::string& node) const { return nodes_.at(index_of(node)).rack; }
    std::size_t blocks_on(const std::string& node) const { return nodes_.at(index_of(node)).blocks.size(); }

    // NameNode block-location map: where the live replicas of a block are (in the order
    // they were recorded).
    std::vector<std::string> replica_locations(BlockId id) const {
        std::vector<std::string> out;
        auto it = block_map_.find(id);
        if (it == block_map_.end()) return out;
        for (std::size_t n : it->second) out.push_back(nodes_[n].name);
        return out;
    }

    // To read a file the client asks the NameNode for the block locations and then reads
    // from the closest DataNode: hosts sorted by ascending distance (p. 924).
    std::vector<BlockLocation> get_block_locations(const std::string& path, const std::string& client) const {
        std::vector<BlockLocation> out;
        std::uint64_t offset = 0;
        for (BlockId id : inode(path).blocks) {
            std::vector<std::string> hosts = replica_locations(id);
            std::stable_sort(hosts.begin(), hosts.end(), [&](const std::string& a, const std::string& b) {
                return distance(client, a) < distance(client, b);
            });
            const std::uint64_t len = blocks_.at(id).length;
            out.push_back(BlockLocation{id, offset, len, hosts});
            offset += len;
        }
        return out;
    }

    // Block Report of one DataNode (p. 923).
    std::vector<BlockReportEntry> block_report(const std::string& node) const {
        std::vector<BlockReportEntry> rep;
        const DataNode& d = nodes_.at(index_of(node));
        if (!d.alive) return rep;
        for (const auto& kv : d.blocks) rep.push_back(BlockReportEntry{kv.first, kv.second.generation_stamp, kv.second.length});
        return rep;
    }

    // Restart: the namespace image (i-nodes) survives via checkpoint + journal, but block
    // locations are not part of it; they are rebuilt from the DataNodes' block reports (p. 923).
    // Replicas with a stale generation stamp are ignored.
    void restart_name_node() {
        block_map_.clear();
        for (std::size_t n = 0; n < nodes_.size(); ++n)
            for (const BlockReportEntry& e : block_report(nodes_[n].name)) {
                auto it = blocks_.find(e.id);
                if (it != blocks_.end() && it->second.generation_stamp == e.generation_stamp) block_map_[e.id].push_back(n);
            }
    }

    // A DataNode stops sending heartbeats: its replicas are removed from the block map and
    // the affected blocks enter the replication priority queue.
    void fail_data_node(const std::string& name) {
        std::size_t n = index_of(name);
        if (n == npos()) throw std::invalid_argument("fail_data_node: unknown node");
        nodes_[n].alive = false;
        for (auto& kv : block_map_) kv.second.erase(std::remove(kv.second.begin(), kv.second.end(), n), kv.second.end());
    }

    // A failed DataNode comes back with its old replicas; its block report makes some
    // blocks over-replicated, and replicas are removed from the DataNodes with the
    // highest space utilization (most blocks; ties: latest registered) (p. 925).
    // Returns the number of replicas removed.
    std::size_t recover_data_node(const std::string& name) {
        std::size_t n = index_of(name);
        if (n == npos()) throw std::invalid_argument("recover_data_node: unknown node");
        nodes_[n].alive = true;
        for (const BlockReportEntry& e : block_report(name)) {
            auto it = blocks_.find(e.id);
            auto& locs = block_map_[e.id];
            if (it != blocks_.end() && it->second.generation_stamp == e.generation_stamp &&
                std::find(locs.begin(), locs.end(), n) == locs.end())
                locs.push_back(n);
        }
        std::size_t removed = 0;
        for (auto& kv : block_map_) {
            const std::size_t want = blocks_.at(kv.first).replication;
            while (kv.second.size() > want) {
                auto victim = std::max_element(kv.second.begin(), kv.second.end(), [&](std::size_t a, std::size_t b) {
                    if (nodes_[a].blocks.size() != nodes_[b].blocks.size()) return nodes_[a].blocks.size() < nodes_[b].blocks.size();
                    return a < b;
                });
                nodes_[*victim].blocks.erase(kv.first);
                kv.second.erase(victim);
                ++removed;
            }
        }
        return removed;
    }

    // Replication priority queue (p. 924): under-replicated blocks, fewest live replicas first.
    std::vector<BlockId> replication_queue() const {
        std::vector<std::pair<std::size_t, BlockId>> q;
        for (const auto& kv : blocks_) {
            std::size_t live = live_replicas(kv.first);
            if (live < std::min(kv.second.replication, live_node_count())) q.emplace_back(live, kv.first);
        }
        std::sort(q.begin(), q.end());
        std::vector<BlockId> out;
        for (const auto& e : q) out.push_back(e.second);
        return out;
    }

    // Background thread (pp. 924-925): for each queued block a DataNode holding a replica
    // copies it to new targets, preferring racks that hold no replica yet. Returns the
    // number of replicas created. Blocks with no surviving replica cannot be repaired.
    std::size_t process_replication_queue() {
        std::size_t created = 0;
        for (BlockId id : replication_queue()) {
            std::vector<std::size_t>& locs = block_map_[id];
            if (locs.empty()) continue;
            const BlockInfo& src = nodes_[locs.front()].blocks.at(id);
            const std::size_t want = std::min(blocks_.at(id).replication, live_node_count());
            while (locs.size() < want) {
                std::size_t t = pick(locs, [&](std::size_t c) { return !rack_used(locs, nodes_[c].rack); });
                if (t == npos()) t = pick(locs, [](std::size_t) { return true; });
                if (t == npos()) break;
                nodes_[t].blocks[id] = src;
                locs.push_back(t);
                ++created;
            }
        }
        return created;
    }

    std::size_t live_replicas(BlockId id) const {
        auto it = block_map_.find(id);
        return it == block_map_.end() ? 0 : it->second.size();
    }

private:
    struct BlockInfo {
        BlockId id;
        std::uint64_t length;
        std::uint64_t generation_stamp;
        std::size_t replication;  // target number of replicas
    };
    struct DataNode {
        std::string name;
        std::string rack;
        bool alive;
        std::map<BlockId, BlockInfo> blocks;  // replicas stored in the node's native file system
    };
    struct INode {
        std::string path;
        std::uint64_t size;
        std::size_t replication;
        std::vector<BlockId> blocks;
        std::string writer;
    };

    std::uint64_t block_size_;
    std::size_t default_replication_;
    std::vector<DataNode> nodes_;
    std::map<std::string, INode> inodes_;                      // NameNode namespace
    std::map<BlockId, BlockInfo> blocks_;                      // NameNode block metadata
    std::map<BlockId, std::vector<std::size_t>> block_map_;    // block -> DataNodes (from reports)
    BlockId next_block_id_ = 1;

    static constexpr std::size_t npos() { return static_cast<std::size_t>(-1); }

    std::size_t index_of(const std::string& name) const {
        for (std::size_t i = 0; i < nodes_.size(); ++i)
            if (nodes_[i].name == name) return i;
        return npos();
    }

    std::size_t live_node_count() const {
        std::size_t n = 0;
        for (const auto& d : nodes_) n += d.alive ? 1 : 0;
        return n;
    }

    INode& inode(const std::string& path) {
        auto it = inodes_.find(path);
        if (it == inodes_.end()) throw std::invalid_argument("no such file: " + path);
        return it->second;
    }
    const INode& inode(const std::string& path) const {
        auto it = inodes_.find(path);
        if (it == inodes_.end()) throw std::invalid_argument("no such file: " + path);
        return it->second;
    }

    bool rack_used(const std::vector<std::size_t>& chosen, const std::string& rack) const {
        for (std::size_t c : chosen)
            if (nodes_[c].rack == rack) return true;
        return false;
    }

    // Least-loaded live node not in `chosen` satisfying pred (npos if none).
    template <class Pred>
    std::size_t pick(const std::vector<std::size_t>& chosen, Pred pred) const {
        std::size_t best = npos();
        for (std::size_t i = 0; i < nodes_.size(); ++i) {
            if (!nodes_[i].alive || std::find(chosen.begin(), chosen.end(), i) != chosen.end() || !pred(i)) continue;
            if (best == npos() || nodes_[i].blocks.size() < nodes_[best].blocks.size()) best = i;
        }
        return best;
    }

    std::vector<std::size_t> choose_target_indexes(const std::string& writer, std::size_t replication,
                                                   std::vector<std::size_t> chosen) const {
        const std::size_t r = std::min(replication, live_node_count());
        auto add = [&](std::size_t i) { if (i != npos()) chosen.push_back(i); };
        auto any = [](std::size_t) { return true; };
        if (chosen.size() < r) {
            // 1st: the writer's own node when it is a live DataNode.
            std::size_t w = index_of(writer);
            add(w != npos() && nodes_[w].alive ? w : pick(chosen, any));
        }
        if (chosen.size() < r) {
            // 2nd: a different rack from the 1st (any other node if there is only one rack).
            const std::string rack1 = nodes_[chosen[0]].rack;
            std::size_t c = pick(chosen, [&](std::size_t i) { return nodes_[i].rack != rack1; });
            add(c != npos() ? c : pick(chosen, any));
        }
        if (chosen.size() < r) {
            // 3rd: same rack as the 2nd, different node.
            const std::string rack2 = nodes_[chosen[1]].rack;
            std::size_t c = pick(chosen, [&](std::size_t i) { return nodes_[i].rack == rack2; });
            if (c == npos()) c = pick(chosen, [&](std::size_t i) { return !rack_used(chosen, nodes_[i].rack); });
            add(c != npos() ? c : pick(chosen, any));
        }
        while (chosen.size() < r) {
            // Further replicas: as many different racks as possible (p. 925).
            std::size_t c = pick(chosen, [&](std::size_t i) { return !rack_used(chosen, nodes_[i].rack); });
            if (c == npos()) c = pick(chosen, any);
            if (c == npos()) break;
            chosen.push_back(c);
        }
        return chosen;
    }
};

}  // namespace mapreduce
}  // namespace dbbook

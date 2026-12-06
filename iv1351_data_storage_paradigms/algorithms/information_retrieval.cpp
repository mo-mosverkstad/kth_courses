// Elmasri & Navathe, Fundamentals of Database Systems, 7th ed.
// Chapter 27: Introduction to Information Retrieval and Web Search
//
// Implemented algorithms:
//   - Text preprocessing (Section 27.4, pp. 1037-1040)
//       tokenizing with the Lucene StandardTokenizer hyphen rule (split on hyphens unless
//       the token contains a digit, e.g. AK-47) (Section 27.4.4, p. 1040)
//                                       -> TextPreprocessor::tokenize
//       case folding (p. 1040)           -> TextPreprocessor::fold_case
//       stopword removal with the AP89 list (Section 27.4.1, p. 1037)
//                                       -> TextPreprocessor::is_stopword / default_stopwords
//       stemming, a SIMPLIFIED suffix-stripping stemmer (not the full Porter algorithm)
//       (Section 27.4.2, p. 1038)        -> TextPreprocessor::stem
//       thesaurus: synonym -> main word lookup and expansion (Section 27.4.3, p. 1038)
//                                       -> TextPreprocessor::add_thesaurus_entry /
//                                          thesaurus_lookup / expand
//       full pipeline with original token positions
//                                       -> TextPreprocessor::preprocess / normalize_term / terms
//   - Inverted indexing (Section 27.5, pp. 1040-1042)
//       construction steps 1-3 (p. 1041): break into vocabulary terms, collect document
//       statistics in a document lookup table, invert document-term into term-document
//       stream with term frequencies and positions (term-document-position vectors,
//       Figure 27.4, p. 1042)            -> InvertedIndex::add_document / build /
//                                          break_into_vocabulary_terms /
//                                          collect_document_statistics / invert
//       vocabulary, posting lists, document frequency n_i / df_i
//                                       -> InvertedIndex::vocabulary / postings /
//                                          document_frequency / term_frequency / positions /
//                                          postings_as_string
//       three-step search (p. 1042): vocabulary search, document information retrieval
//       (step 3, manipulation, is done by the query classes below)
//                                       -> InvertedIndex::vocabulary_search /
//                                          retrieve_document_information
//   - Retrieval models (Section 27.2, pp. 1030-1035)
//       Boolean model AND / OR / NOT over posting lists (Section 27.2.1, p. 1030)
//                                       -> BooleanRetrieval::op_and / op_or / op_not / op_and_not
//       Boolean queries with AND, OR, NOT, ( ), +, - (Section 27.3.2, pp. 1035-1036)
//                                       -> BooleanRetrieval::evaluate
//       vector space model: TF_ij = f_ij / sum_i f_ij, IDF_i = log(N / n_i),
//       w_ij = TF_ij * IDF_i, cosine(d_j, q), rel(D_j, Q) = sum_{i in Q} TF_ij * IDF_i
//       (Section 27.2.2, pp. 1031-1032)  -> VectorSpaceModel::tf / idf / weight /
//                                          document_vector / query_vector / cosine /
//                                          rank_by_cosine / rel / rank_by_rel
//       Rocchio relevance feedback q_e = alpha q + beta/|D_r| sum d_r - gamma/|D_nr| sum d_nr
//       (p. 1032)                        -> VectorSpaceModel::rocchio
//       probabilistic model: Bayes' rule, decision rule P(D|R)P(R) > P(D|NR)P(NR),
//       likelihood ratio P(D|R)/P(D|NR), term independence (naive Bayes)
//       (Section 27.2.3, p. 1033)        -> BM25::posterior / classify_relevant /
//                                          likelihood_ratio / naive_bayes_document_probability
//       BM25 / Okapi score with k1, b, k2 (p. 1034)
//                                       -> BM25::okapi / idf_component /
//                                          document_term_component / query_term_component / rank
//       semantic model (Section 27.2.4, pp. 1034-1035): description only, see the comment
//       above class QueryProcessor
//   - Query types (Section 27.3, pp. 1035-1037)
//       keyword (implicit AND ranked first, also partial matches) (27.3.1)
//                                       -> QueryProcessor::keyword_query
//       Boolean (27.3.2)                 -> QueryProcessor::boolean_query
//       phrase using positions (27.3.3)  -> QueryProcessor::phrase_query
//       proximity within k words, unordered (NEAR) or ordered (AFTER / ADJ) (27.3.4)
//                                       -> QueryProcessor::proximity_query
//       trailing wildcard data*, expanded to an OR over vocabulary terms as Lucene does
//       (27.3.5)                         -> QueryProcessor::expand_wildcard / wildcard_query
//       natural language, keyword fallback (27.3.6)
//                                       -> QueryProcessor::natural_language_query
//   - Evaluation measures (Section 27.6, pp. 1044-1047)
//       TP / FP / FN / TN (Figure 27.5), Recall = |Hits|/|Relevant|,
//       Precision = |Hits|/|Retrieved| (p. 1045)
//                                       -> Evaluation::classify / recall / precision
//       ranked r(i) = |S_i|/|D_q|, p(i) = |S_i|/i (precision at k) (p. 1045, Table 27.2)
//                                       -> Evaluation::ranked_recall / ranked_precision
//       average precision P_avg (p. 1046) -> Evaluation::average_precision /
//                                          average_precision_over_retrieved_relevant
//       recall/precision curve at recall levels 0%, 10%, ..., 100% (p. 1046)
//                                       -> Evaluation::recall_precision_points /
//                                          interpolated_precision_at_recall_levels
//       F-score F = 2pr/(p + r) = 2/(1/p + 1/r) (pp. 1046-1047)
//                                       -> Evaluation::f_score / f_score_harmonic
//   - Web search and analysis (Section 27.7.3, pp. 1050-1051)
//       PageRank P(A) = (1 - d) + d (P(T1)/C(T1) + ... + P(Tn)/C(Tn)), iterative, d = 0.85
//                                       -> PageRank::compute_book_form
//       PageRank as a probability distribution summing to one (p. 1051)
//                                       -> PageRank::compute
//       HITS: sampling component (focused set S) and weight propagation with hub /
//       authority updates and normalization to sum 1
//                                       -> HITS::sampling_component / weight_propagation / compute
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dbbook {
namespace ir {

// Sparse term-weight vector of the vector space model (Section 27.2.2, p. 1031).
using TermVector = std::map<std::string, double>;

// A preprocessed vocabulary term together with its position (1-based) in the original
// token stream. Positions count every token, stopwords included, which is how Figure 27.4
// (p. 1042) numbers them ("inverted" is word 8 of document 1).
struct Token {
    std::string term;
    std::size_t position;
};

// Which preprocessing steps of Section 27.4 to apply.
struct PreprocessingOptions {
    bool case_folding = true;      // Section 27.4.4 (p. 1040)
    bool remove_stopwords = true;  // Section 27.4.1 (p. 1037)
    bool stemming = true;          // Section 27.4.2 (p. 1038)
    bool use_thesaurus = true;     // Section 27.4.3 (p. 1038)
};

// ---------------------------------------------------------------------------------------
// Section 27.4 Text Preprocessing (pp. 1037-1040)
// ---------------------------------------------------------------------------------------
class TextPreprocessor {
public:
    TextPreprocessor() : TextPreprocessor(PreprocessingOptions{}) {}
    explicit TextPreprocessor(PreprocessingOptions options)
        : options_(options), stopwords_(default_stopwords()) {}

    const PreprocessingOptions& options() const { return options_; }
    void set_options(PreprocessingOptions options) { options_ = options; }

    // Section 27.4.1 (p. 1037): the AP89 stopwords in decreasing frequency (the ... it),
    // plus a few more articles, pronouns, conjunctions and question words that the book
    // says are generally classified as stopwords.
    static std::set<std::string> default_stopwords() {
        return {"the", "of",   "to",   "a",    "and",  "in",  "said", "for",  "that", "was",
                "on",  "he",   "is",   "with", "at",   "by",  "it",   "an",   "this", "be",
                "or",  "not",  "are",  "as",   "from", "what", "which", "who"};
    }
    void set_stopwords(std::set<std::string> words) { stopwords_ = std::move(words); }
    void add_stopword(const std::string& word) { stopwords_.insert(fold_case(word)); }
    bool is_stopword(const std::string& word) const { return stopwords_.count(fold_case(word)) > 0; }

    // Section 27.4.4 (p. 1040): tokens are runs of letters, digits and hyphens; other
    // punctuation separates tokens. Hyphen rule of Lucene's StandardTokenizer: a hyphen
    // is a delimiter unless the token contains a digit (AK-47 stays one token).
    static std::vector<std::string> tokenize(const std::string& text) {
        std::vector<std::string> raw;
        std::string cur;
        for (char ch : text) {
            const unsigned char c = static_cast<unsigned char>(ch);
            if (std::isalnum(c) || ch == '-') {
                cur.push_back(ch);
            } else if (!cur.empty()) {
                raw.push_back(cur);
                cur.clear();
            }
        }
        if (!cur.empty()) raw.push_back(cur);

        std::vector<std::string> tokens;
        for (const std::string& t : raw) {
            const bool has_digit = std::any_of(t.begin(), t.end(), [](char ch) {
                return std::isdigit(static_cast<unsigned char>(ch)) != 0;
            });
            if (has_digit) {
                const std::size_t first = t.find_first_not_of('-');
                if (first == std::string::npos) continue;
                const std::size_t last = t.find_last_not_of('-');
                tokens.push_back(t.substr(first, last - first + 1));
            } else {
                std::string part;
                for (char ch : t) {
                    if (ch == '-') {
                        if (!part.empty()) tokens.push_back(part);
                        part.clear();
                    } else {
                        part.push_back(ch);
                    }
                }
                if (!part.empty()) tokens.push_back(part);
            }
        }
        return tokens;
    }

    // Section 27.4.4 (p. 1040): case-insensitive search by converting to lowercase.
    static std::string fold_case(const std::string& word) {
        std::string out = word;
        for (char& ch : out) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return out;
    }

    // Section 27.4.2 (p. 1038): a SIMPLIFIED suffix-stripping stemmer, NOT the full Porter
    // algorithm. Step A handles plurals like Porter's step 1a (sses -> ss, ies -> y,
    // ss -> ss, s -> ""), step B strips the first matching suffix of a short list while
    // leaving a stem of at least 3 characters. It maps the book's example computer,
    // computing, computable, computation to 'comput'.
    static std::string stem(const std::string& word) {
        std::string w = word;
        if (ends_with(w, "sses")) {
            w.erase(w.size() - 2);
        } else if (ends_with(w, "ies") && w.size() > 4) {
            w.replace(w.size() - 3, 3, "y");
        } else if (ends_with(w, "ss")) {
            // keep: glass, class
        } else if (ends_with(w, "s") && w.size() > 3 && w[w.size() - 2] != 'u') {
            w.pop_back();
        }
        const char* const suffixes[] = {"ation", "able", "ible", "ing", "er", "ed", "ly"};
        for (const char* s : suffixes) {
            const std::string suffix(s);
            if (ends_with(w, suffix) && w.size() >= suffix.size() + 3) {
                w.erase(w.size() - suffix.size());
                break;
            }
        }
        return w;
    }

    // Section 27.4.3 (p. 1038): a thesaurus lists, for each concept, the main word that
    // describes it and its synonyms; a synonym is converted to its main word.
    void add_thesaurus_entry(const std::string& main_word, const std::vector<std::string>& synonyms) {
        const std::string m = fold_case(main_word);
        synonyms_of_[m].insert(m);
        main_word_of_[m] = m;
        for (const std::string& s : synonyms) {
            const std::string f = fold_case(s);
            main_word_of_[f] = m;
            synonyms_of_[m].insert(f);
        }
    }
    // Lookup: the main word of a synonym, or the word itself if it is not in the thesaurus.
    std::string thesaurus_lookup(const std::string& word) const {
        const auto it = main_word_of_.find(fold_case(word));
        return it == main_word_of_.end() ? word : it->second;
    }
    // Thesaurus expansion: main word plus all synonyms, sorted.
    std::vector<std::string> expand(const std::string& word) const {
        const std::string m = fold_case(thesaurus_lookup(word));
        const auto it = synonyms_of_.find(m);
        if (it == synonyms_of_.end()) return {fold_case(word)};
        return std::vector<std::string>(it->second.begin(), it->second.end());
    }

    // One raw token -> index term, or "" if it is a stopword. Order: case folding,
    // stopword removal, thesaurus (looked up on the surface word), stemming.
    std::string normalize_term(const std::string& token) const {
        std::string t = options_.case_folding ? fold_case(token) : token;
        if (options_.remove_stopwords && is_stopword(t)) return "";
        if (options_.use_thesaurus) t = thesaurus_lookup(t);
        if (options_.stemming) t = stem(t);
        return t;
    }

    // Full pipeline of Figure 27.1 (p. 1029) for a text; keeps original token positions.
    std::vector<Token> preprocess(const std::string& text) const {
        std::vector<Token> out;
        const std::vector<std::string> raw = tokenize(text);
        for (std::size_t i = 0; i < raw.size(); ++i) {
            std::string t = normalize_term(raw[i]);
            if (!t.empty()) out.push_back(Token{std::move(t), i + 1});
        }
        return out;
    }
    std::vector<std::string> terms(const std::string& text) const {
        std::vector<std::string> out;
        for (const Token& t : preprocess(text)) out.push_back(t.term);
        return out;
    }

private:
    static bool ends_with(const std::string& w, const std::string& suffix) {
        return w.size() >= suffix.size() && w.compare(w.size() - suffix.size(), suffix.size(), suffix) == 0;
    }

    PreprocessingOptions options_;
    std::set<std::string> stopwords_;
    std::map<std::string, std::string> main_word_of_;
    std::map<std::string, std::set<std::string>> synonyms_of_;
};

// ---------------------------------------------------------------------------------------
// Section 27.5 Inverted Indexing (pp. 1040-1042)
// ---------------------------------------------------------------------------------------

// Document information for one term in one document: doc id, occurrence count (f_ij)
// and the offsets where the term occurs (p. 1040).
struct Posting {
    int doc_id = 0;
    std::size_t term_frequency = 0;
    std::vector<std::size_t> positions;
};

// Row of the document lookup table (step 2, p. 1041).
struct DocumentStatistics {
    int doc_id = 0;
    std::size_t length_in_bytes = 0;  // dl_j as BM25 defines it (p. 1034)
    std::size_t term_count = 0;       // sum_i f_ij, the TF denominator (p. 1032)
    std::map<std::string, std::size_t> term_frequencies;
};

class InvertedIndex {
public:
    InvertedIndex() = default;
    explicit InvertedIndex(TextPreprocessor preprocessor) : preprocessor_(std::move(preprocessor)) {}

    const TextPreprocessor& preprocessor() const { return preprocessor_; }
    TextPreprocessor& preprocessor() { return preprocessor_; }

    void build(const std::vector<std::pair<int, std::string>>& documents) {
        for (const auto& d : documents) add_document(d.first, d.second);
    }

    // The three construction steps of p. 1041.
    void add_document(int doc_id, const std::string& text) {
        if (documents_.count(doc_id) > 0) throw std::invalid_argument("duplicate document id");
        const std::vector<Token> tokens = break_into_vocabulary_terms(text);  // step 1
        collect_document_statistics(doc_id, text, tokens);                     // step 2
        invert(doc_id, tokens);                                                // step 3
    }

    // Step 1: tokenizing, cleansing, stopword removal, stemming and/or thesaurus.
    std::vector<Token> break_into_vocabulary_terms(const std::string& text) const {
        return preprocessor_.preprocess(text);
    }

    // Step 2: document statistics into the document lookup table.
    void collect_document_statistics(int doc_id, const std::string& text, const std::vector<Token>& tokens) {
        DocumentStatistics s;
        s.doc_id = doc_id;
        s.length_in_bytes = text.size();
        s.term_count = tokens.size();
        for (const Token& t : tokens) ++s.term_frequencies[t.term];
        documents_[doc_id] = std::move(s);
    }

    // Step 3: invert the document-term stream into a term-document stream with term
    // frequencies and positions. Posting lists are kept sorted by doc id.
    void invert(int doc_id, const std::vector<Token>& tokens) {
        std::map<std::string, Posting> local;
        for (const Token& t : tokens) {
            Posting& p = local[t.term];
            p.doc_id = doc_id;
            ++p.term_frequency;
            p.positions.push_back(t.position);
        }
        for (auto& entry : local) {
            std::vector<Posting>& list = index_[entry.first];
            const auto at = std::lower_bound(list.begin(), list.end(), doc_id,
                                             [](const Posting& p, int id) { return p.doc_id < id; });
            list.insert(at, std::move(entry.second));
        }
    }

    std::size_t num_documents() const { return documents_.size(); }

    // Vocabulary: the distinct terms, in lexicographic order (p. 1042).
    std::vector<std::string> vocabulary() const {
        std::vector<std::string> v;
        for (const auto& e : index_) v.push_back(e.first);
        return v;
    }
    bool contains_term(const std::string& term) const { return index_.count(term) > 0; }

    const std::vector<Posting>& postings(const std::string& term) const {
        const auto it = index_.find(term);
        return it == index_.end() ? empty_postings_ : it->second;
    }
    // n_i (p. 1032) = df_i (p. 1034): number of documents containing the term.
    std::size_t document_frequency(const std::string& term) const { return postings(term).size(); }

    // f_ij: occurrences of term i in document j.
    std::size_t term_frequency(const std::string& term, int doc_id) const {
        const DocumentStatistics& s = document(doc_id);
        const auto it = s.term_frequencies.find(term);
        return it == s.term_frequencies.end() ? 0 : it->second;
    }
    std::vector<std::size_t> positions(const std::string& term, int doc_id) const {
        for (const Posting& p : postings(term))
            if (p.doc_id == doc_id) return p.positions;
        return {};
    }
    std::vector<int> documents_containing(const std::string& term) const {
        std::vector<int> ids;
        for (const Posting& p : postings(term)) ids.push_back(p.doc_id);
        return ids;
    }
    std::vector<int> all_document_ids() const {
        std::vector<int> ids;
        for (const auto& e : documents_) ids.push_back(e.first);
        return ids;
    }
    bool has_document(int doc_id) const { return documents_.count(doc_id) > 0; }
    const DocumentStatistics& document(int doc_id) const {
        const auto it = documents_.find(doc_id);
        if (it == documents_.end()) throw std::out_of_range("unknown document id");
        return it->second;
    }
    // avdl (p. 1034), in bytes as the book defines document length.
    double average_document_length_bytes() const {
        if (documents_.empty()) return 0.0;
        double total = 0.0;
        for (const auto& e : documents_) total += static_cast<double>(e.second.length_in_bytes);
        return total / static_cast<double>(documents_.size());
    }

    // Term-document-position vector written as in Figure 27.4: "1:2, 1:5".
    std::string postings_as_string(const std::string& term) const {
        std::ostringstream os;
        bool first = true;
        for (const Posting& p : postings(term)) {
            for (std::size_t pos : p.positions) {
                if (!first) os << ", ";
                os << p.doc_id << ":" << pos;
                first = false;
            }
        }
        return os.str();
    }

    // Vocabulary terms starting with a prefix (ordered vocabulary, used by wildcard queries).
    std::vector<std::string> terms_with_prefix(const std::string& prefix) const {
        std::vector<std::string> out;
        for (auto it = index_.lower_bound(prefix); it != index_.end(); ++it) {
            if (it->first.compare(0, prefix.size(), prefix) != 0) break;
            out.push_back(it->first);
        }
        return out;
    }

    // Searching, step 1 (p. 1042): vocabulary search. The query word is preprocessed like
    // the documents; returns the index term or "" (stopword or not in the vocabulary).
    std::string vocabulary_search(const std::string& word) const {
        const std::vector<Token> t = preprocessor_.preprocess(word);
        if (t.size() != 1 || !contains_term(t[0].term)) return "";
        return t[0].term;
    }
    // Searching, step 2 (p. 1042): document information retrieval for the term.
    const std::vector<Posting>& retrieve_document_information(const std::string& word) const {
        return postings(vocabulary_search(word));
    }

private:
    TextPreprocessor preprocessor_;
    std::map<std::string, std::vector<Posting>> index_;  // vocabulary -> posting list
    std::map<int, DocumentStatistics> documents_;        // document lookup table
    std::vector<Posting> empty_postings_;
};

// ---------------------------------------------------------------------------------------
// Section 27.2.1 Boolean Model (p. 1030) and Section 27.3.2 Boolean Queries (pp. 1035-1036)
// ---------------------------------------------------------------------------------------
class BooleanRetrieval {
public:
    explicit BooleanRetrieval(const InvertedIndex& index) : index_(index) {}

    // AND: merge-intersection of two sorted posting lists of doc ids.
    static std::vector<int> op_and(const std::vector<int>& a, const std::vector<int>& b) {
        std::vector<int> out;
        std::set_intersection(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out));
        return out;
    }
    // OR: merge-union.
    static std::vector<int> op_or(const std::vector<int>& a, const std::vector<int>& b) {
        std::vector<int> out;
        std::set_union(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out));
        return out;
    }
    // AND NOT (the book's binary NOT and the '-' operator): documents of a without b.
    static std::vector<int> op_and_not(const std::vector<int>& a, const std::vector<int>& b) {
        std::vector<int> out;
        std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out));
        return out;
    }
    // Unary NOT: complement with respect to the whole collection.
    std::vector<int> op_not(const std::vector<int>& a) const { return op_and_not(index_.all_document_ids(), a); }

    // Sorted doc ids containing a query word. A word that preprocesses to several terms
    // is the AND of them. A stopword operand matches every document (stopwords occur in
    // 80% or more of documents, p. 1037; this is our deterministic choice, neutral for AND).
    std::vector<int> term_documents(const std::string& word) const {
        const std::vector<std::string> terms = index_.preprocessor().terms(word);
        if (terms.empty()) return index_.all_document_ids();
        std::vector<int> result = index_.documents_containing(terms[0]);
        for (std::size_t i = 1; i < terms.size(); ++i) result = op_and(result, index_.documents_containing(terms[i]));
        return result;
    }

    // Evaluates a Boolean query by the rules of Boolean algebra (p. 1036). Operators are
    // the uppercase words AND, OR, NOT, parentheses, and '+' / '-' directly in front of a
    // term. Adjacent operands are implicitly ANDed (keyword queries, p. 1035).
    // Precedence: NOT, +, - bind tightest, then AND, then OR.
    std::vector<int> evaluate(const std::string& query) const {
        const std::vector<std::string> toks = lex(query);
        if (toks.empty()) return {};
        std::size_t pos = 0;
        std::vector<int> result = parse_or(toks, pos);
        if (pos != toks.size()) throw std::invalid_argument("unexpected token in Boolean query: " + toks[pos]);
        return result;
    }

private:
    static std::vector<std::string> lex(const std::string& query) {
        std::vector<std::string> toks;
        std::string cur;
        auto flush = [&]() {
            if (!cur.empty()) toks.push_back(cur);
            cur.clear();
        };
        for (char ch : query) {
            if (std::isspace(static_cast<unsigned char>(ch))) {
                flush();
            } else if (ch == '(' || ch == ')') {
                flush();
                toks.push_back(std::string(1, ch));
            } else if ((ch == '+' || ch == '-') && cur.empty()) {
                toks.push_back(std::string(1, ch));
            } else {
                cur.push_back(ch);
            }
        }
        flush();
        return toks;
    }
    std::vector<int> parse_or(const std::vector<std::string>& toks, std::size_t& pos) const {
        std::vector<int> result = parse_and(toks, pos);
        while (pos < toks.size() && toks[pos] == "OR") {
            ++pos;
            result = op_or(result, parse_and(toks, pos));
        }
        return result;
    }
    std::vector<int> parse_and(const std::vector<std::string>& toks, std::size_t& pos) const {
        std::vector<int> result = parse_unary(toks, pos);
        while (pos < toks.size() && toks[pos] != "OR" && toks[pos] != ")") {
            if (toks[pos] == "AND") ++pos;
            result = op_and(result, parse_unary(toks, pos));
        }
        return result;
    }
    std::vector<int> parse_unary(const std::vector<std::string>& toks, std::size_t& pos) const {
        if (pos >= toks.size()) throw std::invalid_argument("Boolean query ends with an operator");
        if (toks[pos] == "NOT") {
            ++pos;
            return op_not(parse_unary(toks, pos));
        }
        if (toks[pos] == "+") {  // '+' is AND: the term is required
            ++pos;
            return parse_primary(toks, pos);
        }
        if (toks[pos] == "-") {  // '-' is AND NOT: the term is excluded
            ++pos;
            return op_not(parse_primary(toks, pos));
        }
        return parse_primary(toks, pos);
    }
    std::vector<int> parse_primary(const std::vector<std::string>& toks, std::size_t& pos) const {
        if (pos >= toks.size()) throw std::invalid_argument("Boolean query ends with an operator");
        const std::string& t = toks[pos];
        if (t == "(") {
            ++pos;
            std::vector<int> result = parse_or(toks, pos);
            if (pos >= toks.size() || toks[pos] != ")") throw std::invalid_argument("missing ')' in Boolean query");
            ++pos;
            return result;
        }
        if (t == ")" || t == "AND" || t == "OR") throw std::invalid_argument("misplaced operator: " + t);
        ++pos;
        return term_documents(t);
    }

    const InvertedIndex& index_;
};

// ---------------------------------------------------------------------------------------
// Section 27.2.2 Vector Space Model (pp. 1031-1033)
// ---------------------------------------------------------------------------------------
class VectorSpaceModel {
public:
    explicit VectorSpaceModel(const InvertedIndex& index) : index_(index) {}

    // TF_ij = f_ij / sum_{i=1..|V|} f_ij (normalized term frequency, p. 1032).
    double tf(const std::string& term, int doc_id) const {
        const DocumentStatistics& s = index_.document(doc_id);
        if (s.term_count == 0) return 0.0;
        return static_cast<double>(index_.term_frequency(term, doc_id)) / static_cast<double>(s.term_count);
    }
    // IDF_i = log(N / n_i) (p. 1032). The book does not fix the base; we use the natural
    // log (the base scales every weight by the same constant, so cosine rankings and
    // values are unchanged). A term in no document gets 0; a term in every document gets
    // log(1) = 0 as the book notes.
    double idf(const std::string& term) const {
        const std::size_t n = index_.document_frequency(term);
        if (n == 0) return 0.0;
        return std::log(static_cast<double>(index_.num_documents()) / static_cast<double>(n));
    }
    // w_ij = TF_ij * IDF_i.
    double weight(const std::string& term, int doc_id) const { return tf(term, doc_id) * idf(term); }

    // d_j: weights of the terms of document j (sparse; absent terms have weight 0).
    TermVector document_vector(int doc_id) const {
        TermVector v;
        for (const auto& e : index_.document(doc_id).term_frequencies) v[e.first] = weight(e.first, doc_id);
        return v;
    }
    // q: the query is preprocessed like a document; w_iq = TF_iq * IDF_i with TF_iq the
    // query term count over the number of query terms (the document formula applied to q).
    TermVector query_vector(const std::string& query) const {
        const std::vector<std::string> terms = index_.preprocessor().terms(query);
        TermVector v;
        if (terms.empty()) return v;
        std::map<std::string, std::size_t> counts;
        for (const std::string& t : terms) ++counts[t];
        for (const auto& e : counts)
            v[e.first] = static_cast<double>(e.second) / static_cast<double>(terms.size()) * idf(e.first);
        return v;
    }

    // cosine(d_j, q) = sum_i w_ij w_iq / ( sqrt(sum_i w_ij^2) * sqrt(sum_i w_iq^2) ) (p. 1031).
    // A zero vector gives 0. add_one_to_denominator applies the book's remedy against
    // division by zero ("add a 1 to the denominator", p. 1032).
    static double cosine(const TermVector& d, const TermVector& q, bool add_one_to_denominator = false) {
        double dot = 0.0, nd = 0.0, nq = 0.0;
        for (const auto& e : d) {
            nd += e.second * e.second;
            const auto it = q.find(e.first);
            if (it != q.end()) dot += e.second * it->second;
        }
        for (const auto& e : q) nq += e.second * e.second;
        double denom = std::sqrt(nd) * std::sqrt(nq);
        if (add_one_to_denominator) denom += 1.0;
        return denom == 0.0 ? 0.0 : dot / denom;
    }

    // Documents ranked by cosine similarity (descending, ties by doc id); score 0 omitted.
    std::vector<std::pair<int, double>> rank_by_cosine(const std::string& query) const {
        const TermVector q = query_vector(query);
        std::vector<std::pair<int, double>> out;
        for (int id : index_.all_document_ids()) {
            const double s = cosine(document_vector(id), q);
            if (s > 0.0) out.emplace_back(id, s);
        }
        sort_ranking(out);
        return out;
    }

    // rel(D_j, Q) = sum_{i in Q} TF_ij * IDF_i over the distinct query terms (p. 1032).
    double rel(int doc_id, const std::string& query) const {
        const std::vector<std::string> terms = index_.preprocessor().terms(query);
        const std::set<std::string> distinct(terms.begin(), terms.end());
        double sum = 0.0;
        for (const std::string& t : distinct) sum += tf(t, doc_id) * idf(t);
        return sum;
    }
    std::vector<std::pair<int, double>> rank_by_rel(const std::string& query) const {
        std::vector<std::pair<int, double>> out;
        for (int id : index_.all_document_ids()) {
            const double s = rel(id, query);
            if (s > 0.0) out.emplace_back(id, s);
        }
        sort_ranking(out);
        return out;
    }

    // Rocchio relevance feedback (p. 1032):
    //   q_e = alpha q + (beta / |D_r|) sum_{d_r in D_r} d_r - (gamma / |D_nr|) sum_{d_nr in D_nr} d_nr
    // An empty D_r or D_nr contributes nothing. Negative weights are kept as the book's
    // formula gives them (no clipping to 0).
    static TermVector rocchio(const TermVector& q, const std::vector<TermVector>& relevant,
                              const std::vector<TermVector>& nonrelevant, double alpha, double beta, double gamma) {
        TermVector qe;
        for (const auto& e : q) qe[e.first] += alpha * e.second;
        if (!relevant.empty()) {
            const double f = beta / static_cast<double>(relevant.size());
            for (const TermVector& d : relevant)
                for (const auto& e : d) qe[e.first] += f * e.second;
        }
        if (!nonrelevant.empty()) {
            const double f = gamma / static_cast<double>(nonrelevant.size());
            for (const TermVector& d : nonrelevant)
                for (const auto& e : d) qe[e.first] -= f * e.second;
        }
        return qe;
    }

    static void sort_ranking(std::vector<std::pair<int, double>>& r) {
        std::sort(r.begin(), r.end(), [](const std::pair<int, double>& a, const std::pair<int, double>& b) {
            if (a.second != b.second) return a.second > b.second;
            return a.first < b.first;
        });
    }

private:
    const InvertedIndex& index_;
};

// ---------------------------------------------------------------------------------------
// Section 27.2.3 Probabilistic Model (p. 1033) and BM25 / Okapi (p. 1034)
// ---------------------------------------------------------------------------------------
class BM25 {
public:
    // k1 between 1.0 and 2.0, b usually 0.75, k2 between 1 and 1,000 (p. 1034). The book
    // gives ranges only; defaults k1 = 1.2 and k2 = 100 are picked from those ranges.
    explicit BM25(const InvertedIndex& index, double k1 = 1.2, double b = 0.75, double k2 = 100.0)
        : index_(index), k1_(k1), b_(b), k2_(k2) {}

    double k1() const { return k1_; }
    double b() const { return b_; }
    double k2() const { return k2_; }

    // ln((N - df_i + 0.5) / (df_i + 0.5)). As in the book's formula it is negative when a
    // term occurs in more than half of the documents.
    double idf_component(const std::string& term) const {
        const double N = static_cast<double>(index_.num_documents());
        const double df = static_cast<double>(index_.document_frequency(term));
        return std::log((N - df + 0.5) / (df + 0.5));
    }
    // (k1 + 1) f_ij / ( k1 (1 - b + b dl_j / avdl) + f_ij ), dl_j in bytes.
    double document_term_component(const std::string& term, int doc_id) const {
        const double f = static_cast<double>(index_.term_frequency(term, doc_id));
        const double dl = static_cast<double>(index_.document(doc_id).length_in_bytes);
        const double avdl = index_.average_document_length_bytes();
        const double norm = avdl > 0.0 ? dl / avdl : 0.0;
        return (k1_ + 1.0) * f / (k1_ * (1.0 - b_ + b_ * norm) + f);
    }
    // (k2 + 1) f_iq / (k2 + f_iq).
    double query_term_component(std::size_t f_iq) const {
        const double f = static_cast<double>(f_iq);
        return (k2_ + 1.0) * f / (k2_ + f);
    }

    // okapi(d_j, q) = sum over t_i in q and d_j of the three factors (p. 1034).
    double okapi(int doc_id, const std::string& query) const {
        std::map<std::string, std::size_t> f_q;
        for (const std::string& t : index_.preprocessor().terms(query)) ++f_q[t];
        double score = 0.0;
        for (const auto& e : f_q) {
            if (index_.term_frequency(e.first, doc_id) == 0) continue;
            score += idf_component(e.first) * document_term_component(e.first, doc_id) * query_term_component(e.second);
        }
        return score;
    }
    // Documents containing at least one query term, by descending Okapi score.
    std::vector<std::pair<int, double>> rank(const std::string& query) const {
        const std::vector<std::string> terms = index_.preprocessor().terms(query);
        std::set<int> candidates;
        for (const std::string& t : terms)
            for (int id : index_.documents_containing(t)) candidates.insert(id);
        std::vector<std::pair<int, double>> out;
        for (int id : candidates) out.emplace_back(id, okapi(id, query));
        VectorSpaceModel::sort_ranking(out);
        return out;
    }

    // Bayes' rule P(R|D) = P(D|R) P(R) / P(D) (p. 1033); same form for NR.
    static double posterior(double p_d_given_class, double p_class, double p_d) {
        return p_d == 0.0 ? 0.0 : p_d_given_class * p_class / p_d;
    }
    // Relevant if P(D|R) P(R) > P(D|NR) P(NR) (P(D) discarded).
    static bool classify_relevant(double p_d_given_r, double p_r, double p_d_given_nr, double p_nr) {
        return p_d_given_r * p_r > p_d_given_nr * p_nr;
    }
    // Likelihood ratio P(D|R) / P(D|NR) used as the ranking score.
    static double likelihood_ratio(double p_d_given_r, double p_d_given_nr) {
        return p_d_given_nr == 0.0 ? 0.0 : p_d_given_r / p_d_given_nr;
    }
    // Term independence (naive Bayes): P(D|R) = product of P(t_i|R).
    static double naive_bayes_document_probability(const std::vector<double>& p_terms_given_class) {
        double p = 1.0;
        for (double x : p_terms_given_class) p *= x;
        return p;
    }

private:
    const InvertedIndex& index_;
    double k1_, b_, k2_;
};

// ---------------------------------------------------------------------------------------
// Section 27.3 Types of Queries in IR Systems (pp. 1035-1037)
//
// Section 27.2.4 Semantic Model (pp. 1034-1035), description only: matching is done on
// concepts rather than index terms, using morphological analysis (roots, affixes, parts of
// speech), syntactic analysis (phrases) and semantic analysis (resolving ambiguity,
// generating synonyms), backed by knowledge bases such as Cyc and WordNet. Only the
// thesaurus lookup (TextPreprocessor::expand) touches this area here.
// ---------------------------------------------------------------------------------------
class QueryProcessor {
public:
    explicit QueryProcessor(const InvertedIndex& index) : index_(index) {}

    // 27.3.1 Keyword query: documents containing all keywords come first, followed by
    // documents containing only some (p. 1035); order of the words is ignored. Ranking:
    // number of distinct query terms matched (descending), ties by doc id.
    std::vector<int> keyword_query(const std::string& query) const {
        const std::vector<std::string> terms = index_.preprocessor().terms(query);
        const std::set<std::string> distinct(terms.begin(), terms.end());
        std::map<int, std::size_t> matched;
        for (const std::string& t : distinct)
            for (int id : index_.documents_containing(t)) ++matched[id];
        std::vector<std::pair<int, std::size_t>> r(matched.begin(), matched.end());
        std::stable_sort(r.begin(), r.end(), [](const std::pair<int, std::size_t>& a, const std::pair<int, std::size_t>& b) {
            return a.second > b.second;
        });
        std::vector<int> out;
        for (const auto& e : r) out.push_back(e.first);
        return out;
    }

    // 27.3.2 Boolean query.
    std::vector<int> boolean_query(const std::string& query) const { return BooleanRetrieval(index_).evaluate(query); }

    // 27.3.3 Phrase query: the exact sequence must occur, checked with term positions.
    // Stopwords in the phrase are removed like in the documents, but their positions
    // still count, so "example of an inverted" requires a gap of 3 between the two terms.
    // A phrase of stopwords only ('To be or not to be', p. 1038) matches nothing.
    std::vector<int> phrase_query(const std::string& phrase) const {
        const std::vector<Token> q = index_.preprocessor().preprocess(phrase);
        if (q.empty()) return {};
        std::vector<int> candidates = index_.documents_containing(q[0].term);
        for (std::size_t i = 1; i < q.size(); ++i)
            candidates = BooleanRetrieval::op_and(candidates, index_.documents_containing(q[i].term));
        std::vector<int> out;
        for (int id : candidates) {
            std::vector<std::vector<std::size_t>> pos;
            for (const Token& t : q) pos.push_back(index_.positions(t.term, id));
            for (std::size_t start : pos[0]) {
                bool ok = true;
                for (std::size_t i = 1; i < q.size() && ok; ++i) {
                    const std::size_t want = start + (q[i].position - q[0].position);
                    ok = std::binary_search(pos[i].begin(), pos[i].end(), want);
                }
                if (ok) {
                    out.push_back(id);
                    break;
                }
            }
        }
        return out;
    }

    // 27.3.4 Proximity query: a sequence of words with a maximum allowed distance k.
    // Unordered (NEAR): some occurrence of every word lies in a window of positions whose
    // span (last - first) is at most k. Ordered (AFTER; ADJ is k = 1): occurrences
    // p_1 < p_2 < ... in query order with each gap p_{i+1} - p_i at most k.
    // Stopwords in the word list are ignored.
    std::vector<int> proximity_query(const std::vector<std::string>& words, std::size_t k, bool ordered = false) const {
        std::vector<std::string> terms;
        for (const std::string& w : words) {
            const std::vector<std::string> t = index_.preprocessor().terms(w);
            terms.insert(terms.end(), t.begin(), t.end());
        }
        if (terms.empty()) return {};
        std::vector<int> candidates = index_.documents_containing(terms[0]);
        for (std::size_t i = 1; i < terms.size(); ++i)
            candidates = BooleanRetrieval::op_and(candidates, index_.documents_containing(terms[i]));
        std::vector<int> out;
        for (int id : candidates) {
            const bool hit = ordered ? ordered_within(terms, id, k) : unordered_within(terms, id, k);
            if (hit) out.push_back(id);
        }
        return out;
    }

    // 27.3.5 Wildcard query with trailing characters ('data*'): expanded into the
    // vocabulary terms with that prefix. The prefix is case folded but not stemmed.
    std::vector<std::string> expand_wildcard(const std::string& pattern) const {
        if (pattern.empty() || pattern.back() != '*' || pattern.find('*') != pattern.size() - 1)
            throw std::invalid_argument("only trailing wildcards ('data*') are supported");
        const std::string prefix = TextPreprocessor::fold_case(pattern.substr(0, pattern.size() - 1));
        return index_.terms_with_prefix(prefix);
    }
    // Like Lucene (p. 1037), the expansion is evaluated as one large OR query.
    std::vector<int> wildcard_query(const std::string& pattern) const {
        std::vector<int> result;
        for (const std::string& t : expand_wildcard(pattern))
            result = BooleanRetrieval::op_or(result, index_.documents_containing(t));
        return result;
    }

    // 27.3.6 Natural language query: understanding it needs semantic models; here the
    // question is reduced by preprocessing (stopword removal drops 'what', 'is', ...) and
    // answered as a keyword query.
    std::vector<int> natural_language_query(const std::string& question) const { return keyword_query(question); }

private:
    bool unordered_within(const std::vector<std::string>& terms, int doc_id, std::size_t k) const {
        std::vector<std::string> distinct = terms;
        std::sort(distinct.begin(), distinct.end());
        distinct.erase(std::unique(distinct.begin(), distinct.end()), distinct.end());
        std::vector<std::pair<std::size_t, std::size_t>> occ;  // (position, term index)
        for (std::size_t t = 0; t < distinct.size(); ++t)
            for (std::size_t p : index_.positions(distinct[t], doc_id)) occ.emplace_back(p, t);
        std::sort(occ.begin(), occ.end());
        // Sliding window covering all distinct terms; minimal span <= k?
        std::vector<std::size_t> count(distinct.size(), 0);
        std::size_t covered = 0, left = 0;
        for (std::size_t right = 0; right < occ.size(); ++right) {
            if (count[occ[right].second]++ == 0) ++covered;
            while (covered == distinct.size()) {
                if (occ[right].first - occ[left].first <= k) return true;
                if (--count[occ[left].second] == 0) --covered;
                ++left;
            }
        }
        return false;
    }
    bool ordered_within(const std::vector<std::string>& terms, int doc_id, std::size_t k) const {
        std::vector<std::size_t> reachable = index_.positions(terms[0], doc_id);
        for (std::size_t i = 1; i < terms.size() && !reachable.empty(); ++i) {
            std::vector<std::size_t> next;
            for (std::size_t p : index_.positions(terms[i], doc_id)) {
                for (std::size_t q : reachable) {
                    if (p > q && p - q <= k) {
                        next.push_back(p);
                        break;
                    }
                }
            }
            reachable = next;
        }
        return !reachable.empty();
    }

    const InvertedIndex& index_;
};

// ---------------------------------------------------------------------------------------
// Section 27.6 Evaluation Measures of Search Relevance (pp. 1044-1047)
// ---------------------------------------------------------------------------------------
struct ConfusionCounts {
    std::size_t true_positives = 0;   // hits
    std::size_t false_positives = 0;  // false alarms
    std::size_t false_negatives = 0;  // misses
    std::size_t true_negatives = 0;   // correct rejections
};

class Evaluation {
public:
    // Figure 27.5 (p. 1045): retrieved versus relevant within a collection of given size.
    static ConfusionCounts classify(const std::set<int>& retrieved, const std::set<int>& relevant,
                                    std::size_t collection_size) {
        ConfusionCounts c;
        c.true_positives = hits(retrieved, relevant);
        c.false_positives = retrieved.size() - c.true_positives;
        c.false_negatives = relevant.size() - c.true_positives;
        const std::size_t union_size = retrieved.size() + relevant.size() - c.true_positives;
        c.true_negatives = collection_size >= union_size ? collection_size - union_size : 0;
        return c;
    }
    // Recall = |Hits| / |Relevant| (p. 1045).
    static double recall(const std::set<int>& retrieved, const std::set<int>& relevant) {
        return relevant.empty() ? 0.0 : static_cast<double>(hits(retrieved, relevant)) / static_cast<double>(relevant.size());
    }
    // Precision = |Hits| / |Retrieved| (p. 1045).
    static double precision(const std::set<int>& retrieved, const std::set<int>& relevant) {
        return retrieved.empty() ? 0.0 : static_cast<double>(hits(retrieved, relevant)) / static_cast<double>(retrieved.size());
    }

    // |S_i|: relevant documents among the first i of the ranking.
    static std::size_t relevant_in_top(const std::vector<int>& ranking, const std::set<int>& relevant, std::size_t i) {
        std::size_t s = 0;
        for (std::size_t r = 0; r < i && r < ranking.size(); ++r)
            if (relevant.count(ranking[r]) > 0) ++s;
        return s;
    }
    // r(i) = |S_i| / |D_q| (p. 1045), i is 1-based.
    static double ranked_recall(const std::vector<int>& ranking, const std::set<int>& relevant, std::size_t i) {
        if (relevant.empty()) return 0.0;
        return static_cast<double>(relevant_in_top(ranking, relevant, i)) / static_cast<double>(relevant.size());
    }
    // p(i) = |S_i| / i (p. 1045), also the precision at k = i.
    static double ranked_precision(const std::vector<int>& ranking, const std::set<int>& relevant, std::size_t i) {
        if (i == 0) return 0.0;
        return static_cast<double>(relevant_in_top(ranking, relevant, i)) / static_cast<double>(i);
    }

    // Average precision as the formula of p. 1046 gives it:
    //   P_avg = sum_{d_i in D_q} p(i) / |D_q|,
    // p(i) taken at the rank of each relevant document in the ranking; relevant
    // documents never retrieved contribute 0.
    static double average_precision(const std::vector<int>& ranking, const std::set<int>& relevant) {
        if (relevant.empty()) return 0.0;
        return sum_precision_at_relevant(ranking, relevant) / static_cast<double>(relevant.size());
    }
    // The book's worked example (p. 1046) divides instead by the number of relevant
    // documents in the list ("only relevant documents are considered"): 6 for Table 27.2.
    static double average_precision_over_retrieved_relevant(const std::vector<int>& ranking, const std::set<int>& relevant) {
        const std::size_t n = relevant_in_top(ranking, relevant, ranking.size());
        return n == 0 ? 0.0 : sum_precision_at_relevant(ranking, relevant) / static_cast<double>(n);
    }

    // Recall/precision curve points (r(i), p(i)) for every rank position (p. 1046).
    static std::vector<std::pair<double, double>> recall_precision_points(const std::vector<int>& ranking,
                                                                          const std::set<int>& relevant) {
        std::vector<std::pair<double, double>> pts;
        for (std::size_t i = 1; i <= ranking.size(); ++i)
            pts.emplace_back(ranked_recall(ranking, relevant, i), ranked_precision(ranking, relevant, i));
        return pts;
    }
    // The curve at recall levels 0%, 10%, ..., 100% (p. 1046). The book does not say how to
    // read precision at a level; we use the usual interpolation: the highest p(i) over all
    // ranks with r(i) >= level, or 0 if the level is never reached.
    static std::vector<double> interpolated_precision_at_recall_levels(const std::vector<int>& ranking,
                                                                       const std::set<int>& relevant) {
        const std::vector<std::pair<double, double>> pts = recall_precision_points(ranking, relevant);
        std::vector<double> out;
        for (int level = 0; level <= 10; ++level) {
            const double r = level / 10.0;
            double best = 0.0;
            for (const auto& p : pts)
                if (p.first >= r - 1e-12) best = std::max(best, p.second);
            out.push_back(best);
        }
        return out;
    }

    // F = 2pr / (p + r) (p. 1047); 0 when p = r = 0.
    static double f_score(double p, double r) { return p + r == 0.0 ? 0.0 : 2.0 * p * r / (p + r); }
    // F = 2 / (1/p + 1/r), the harmonic-mean form (pp. 1046-1047); 0 if p or r is 0.
    static double f_score_harmonic(double p, double r) {
        return (p == 0.0 || r == 0.0) ? 0.0 : 2.0 / (1.0 / p + 1.0 / r);
    }

private:
    static std::size_t hits(const std::set<int>& retrieved, const std::set<int>& relevant) {
        std::size_t n = 0;
        for (int id : retrieved)
            if (relevant.count(id) > 0) ++n;
        return n;
    }
    static double sum_precision_at_relevant(const std::vector<int>& ranking, const std::set<int>& relevant) {
        double sum = 0.0;
        for (std::size_t i = 1; i <= ranking.size(); ++i)
            if (relevant.count(ranking[i - 1]) > 0) sum += ranked_precision(ranking, relevant, i);
        return sum;
    }
};

// ---------------------------------------------------------------------------------------
// Section 27.7.3 PageRank (pp. 1050-1051)
// ---------------------------------------------------------------------------------------
struct PageRankResult {
    std::vector<double> rank;
    std::size_t iterations = 0;
};

class PageRank {
public:
    explicit PageRank(std::size_t num_pages) : out_(num_pages) {}

    std::size_t num_pages() const { return out_.size(); }
    // Forward link (out-edge) from -> to. A repeated link is redundant (p. 1050) and is
    // stored once.
    void add_link(std::size_t from, std::size_t to) {
        check(from);
        check(to);
        out_[from].insert(to);
    }
    // C(X): number of outgoing links of page X.
    std::size_t out_degree(std::size_t page) const { return out_.at(page).size(); }
    // T1..Tn: the pages pointing to page A (backlinks).
    std::vector<std::size_t> backlinks(std::size_t page) const {
        std::vector<std::size_t> b;
        for (std::size_t x = 0; x < out_.size(); ++x)
            if (out_[x].count(page) > 0) b.push_back(x);
        return b;
    }

    // The book's formula, iterated from P = 1 for every page until the largest change is
    // below tolerance (p. 1051):
    //   P(A) = (1 - d) + d (P(T1)/C(T1) + ... + P(Tn)/C(Tn)).
    // Without dangling pages (C(X) = 0) the values sum to N, the number of pages; a
    // dangling page passes nothing on, exactly as the formula reads.
    PageRankResult compute_book_form(double d = 0.85, double tolerance = 1e-12, std::size_t max_iterations = 1000) const {
        check_damping(d);
        const std::size_t n = out_.size();
        PageRankResult r;
        r.rank.assign(n, 1.0);
        for (r.iterations = 0; r.iterations < max_iterations;) {
            std::vector<double> next(n, 1.0 - d);
            for (std::size_t x = 0; x < n; ++x)
                for (std::size_t a : out_[x]) next[a] += d * r.rank[x] / static_cast<double>(out_[x].size());
            ++r.iterations;
            const bool done = max_change(r.rank, next) < tolerance;
            r.rank = std::move(next);
            if (done) break;
        }
        return r;
    }

    // PageRank as the probability distribution of the random surfer (p. 1051): the
    // (1 - d) term is shared over the N pages so that all PageRanks sum to one:
    //   P(A) = (1 - d)/N + d (sum_i P(T_i)/C(T_i) + D/N),
    // D being the rank of dangling pages, spread uniformly (our choice, the book does not
    // treat them; it keeps the sum at one). Without dangling pages this is exactly the
    // book form divided by N.
    PageRankResult compute(double d = 0.85, double tolerance = 1e-12, std::size_t max_iterations = 1000) const {
        check_damping(d);
        const std::size_t n = out_.size();
        PageRankResult r;
        if (n == 0) return r;
        const double N = static_cast<double>(n);
        r.rank.assign(n, 1.0 / N);
        for (r.iterations = 0; r.iterations < max_iterations;) {
            double dangling = 0.0;
            for (std::size_t x = 0; x < n; ++x)
                if (out_[x].empty()) dangling += r.rank[x];
            std::vector<double> next(n, (1.0 - d) / N + d * dangling / N);
            for (std::size_t x = 0; x < n; ++x)
                for (std::size_t a : out_[x]) next[a] += d * r.rank[x] / static_cast<double>(out_[x].size());
            ++r.iterations;
            const bool done = max_change(r.rank, next) < tolerance;
            r.rank = std::move(next);
            if (done) break;
        }
        return r;
    }

private:
    void check(std::size_t page) const {
        if (page >= out_.size()) throw std::out_of_range("page id out of range");
    }
    static void check_damping(double d) {
        if (!(d > 0.0 && d < 1.0)) throw std::invalid_argument("damping factor must satisfy 0 < d < 1");
    }
    static double max_change(const std::vector<double>& a, const std::vector<double>& b) {
        double m = 0.0;
        for (std::size_t i = 0; i < a.size(); ++i) m = std::max(m, std::fabs(a[i] - b[i]));
        return m;
    }

    std::vector<std::set<std::size_t>> out_;  // forward links
};

// ---------------------------------------------------------------------------------------
// Section 27.7.3 The HITS Ranking Algorithm (p. 1051)
// ---------------------------------------------------------------------------------------
struct HITSResult {
    std::vector<double> hub;
    std::vector<double> authority;
    std::size_t iterations = 0;
};

class HITS {
public:
    explicit HITS(std::size_t num_pages) : out_(num_pages) {}

    std::size_t num_pages() const { return out_.size(); }
    void add_link(std::size_t from, std::size_t to) {
        if (from >= out_.size() || to >= out_.size()) throw std::out_of_range("page id out of range");
        out_[from].insert(to);
    }

    // Sampling component: the book only lists the properties of the focused set S
    // (small, rich in relevant pages, contains most of the strongest authorities). We use
    // the simplest construction with those aims: the root set (e.g. the top results of a
    // query) plus every page it points to and every page pointing into it.
    std::set<std::size_t> sampling_component(const std::set<std::size_t>& root_set) const {
        std::set<std::size_t> s = root_set;
        for (std::size_t x = 0; x < out_.size(); ++x) {
            for (std::size_t y : out_[x]) {
                if (root_set.count(x) > 0) s.insert(y);
                if (root_set.count(y) > 0) s.insert(x);
            }
        }
        return s;
    }

    // Weight-propagation component (p. 1051), only links inside S are used:
    //   1. hub = authority = 1 for all pages in S
    //   2. while not converged:
    //      a. authority(p) = sum of hub(q) over pages q in S pointing to p
    //      b. hub(p) = sum of authority(q) over pages q in S pointed at by p (new authorities)
    //      c. normalize so that the hubs in S sum to 1 and the authorities in S sum to 1
    // Converged when no value changes by tolerance or more. Pages outside S get 0.
    HITSResult weight_propagation(const std::set<std::size_t>& S, double tolerance = 1e-12,
                                  std::size_t max_iterations = 1000) const {
        const std::size_t n = out_.size();
        HITSResult r;
        r.hub.assign(n, 0.0);
        r.authority.assign(n, 0.0);
        for (std::size_t p : S) {
            if (p >= n) throw std::out_of_range("page id out of range");
            r.hub[p] = r.authority[p] = 1.0;
        }
        for (r.iterations = 0; r.iterations < max_iterations;) {
            std::vector<double> auth(n, 0.0), hub(n, 0.0);
            for (std::size_t q : S)
                for (std::size_t p : out_[q])
                    if (S.count(p) > 0) auth[p] += r.hub[q];  // step a
            for (std::size_t p : S)
                for (std::size_t q : out_[p])
                    if (S.count(q) > 0) hub[p] += auth[q];  // step b
            normalize(auth);                                // step c
            normalize(hub);
            ++r.iterations;
            double change = 0.0;
            for (std::size_t i = 0; i < n; ++i)
                change = std::max(change, std::max(std::fabs(auth[i] - r.authority[i]), std::fabs(hub[i] - r.hub[i])));
            r.authority = std::move(auth);
            r.hub = std::move(hub);
            if (change < tolerance) break;
        }
        return r;
    }
    // HITS over all pages (S = every page).
    HITSResult compute(double tolerance = 1e-12, std::size_t max_iterations = 1000) const {
        std::set<std::size_t> all;
        for (std::size_t i = 0; i < out_.size(); ++i) all.insert(i);
        return weight_propagation(all, tolerance, max_iterations);
    }

private:
    // Sum-to-one normalization; an all-zero vector is left as is.
    static void normalize(std::vector<double>& v) {
        double sum = 0.0;
        for (double x : v) sum += x;
        if (sum == 0.0) return;
        for (double& x : v) x /= sum;
    }

    std::vector<std::set<std::size_t>> out_;
};

}  // namespace ir
}  // namespace dbbook

// Tests for information_retrieval.cpp (Elmasri & Navathe, 7th ed., Chapter 27).
#include "../information_retrieval.cpp"
#include "testing.cpp"

#include <cmath>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace dbbook::ir;

namespace {

std::string join(const std::vector<int>& v) {
    std::ostringstream os;
    for (std::size_t i = 0; i < v.size(); ++i) os << (i ? "," : "") << v[i];
    return os.str();
}
std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? "," : "") + v[i];
    return s;
}

// Figure 27.4 (p. 1042): the book's three documents. The figure lists unstemmed terms
// ("inverted"), so the index uses stopword removal and case folding but no stemming.
InvertedIndex figure_27_4_index() {
    PreprocessingOptions opt;
    opt.stemming = false;
    InvertedIndex idx{TextPreprocessor(opt)};
    idx.build({{1, "This example shows an example of an inverted index."},
               {2, "Inverted index is a data structure for associating terms to documents."},
               {3, "Stock market index is used for capturing the sentiments of the financial market."}});
    return idx;
}

void test_preprocessing() {
    // Section 27.4.4 (p. 1040): hyphens split unless the token has a digit (AK-47).
    const std::vector<std::string> toks = TextPreprocessor::tokenize("AK-47 state-of-the-art, e-mail!");
    CHECK_EQ(join(toks), std::string("AK-47,state,of,the,art,e,mail"));
    CHECK_EQ(TextPreprocessor::fold_case("HeLLo"), std::string("hello"));

    // Section 27.4.1 (p. 1037): AP89 stopwords.
    TextPreprocessor tp;
    CHECK(tp.is_stopword("The"));
    CHECK(tp.is_stopword("said"));
    CHECK(!tp.is_stopword("database"));

    // Section 27.4.2 (p. 1038): 'comput' is the stem of computer, computing, computable,
    // computation (simplified stemmer).
    CHECK_EQ(TextPreprocessor::stem("computer"), std::string("comput"));
    CHECK_EQ(TextPreprocessor::stem("computing"), std::string("comput"));
    CHECK_EQ(TextPreprocessor::stem("computable"), std::string("comput"));
    CHECK_EQ(TextPreprocessor::stem("computation"), std::string("comput"));
    CHECK_EQ(TextPreprocessor::stem("computers"), std::string("comput"));
    CHECK_EQ(TextPreprocessor::stem("ponies"), std::string("pony"));
    CHECK_EQ(TextPreprocessor::stem("classes"), std::string("class"));
    CHECK_EQ(TextPreprocessor::stem("glass"), std::string("glass"));
    CHECK_EQ(TextPreprocessor::stem("inverted"), std::string("invert"));

    // Pipeline keeps original positions: "The(1) cats(2) are(3) running(4)".
    const std::vector<Token> t = tp.preprocess("The cats are running");
    CHECK_EQ(t.size(), std::size_t{2});
    CHECK_EQ(t[0].term, std::string("cat"));
    CHECK_EQ(t[0].position, std::size_t{2});
    CHECK_EQ(t[1].term, std::string("runn"));  // simplified stemmer: no consonant undoubling
    CHECK_EQ(t[1].position, std::size_t{4});

    // Section 27.4.3 (p. 1038): synonyms are converted to the main word; expansion lookup.
    tp.add_thesaurus_entry("car", {"automobile", "auto"});
    CHECK_EQ(tp.thesaurus_lookup("Automobile"), std::string("car"));
    CHECK_EQ(join(tp.terms("Automobile auto car")), std::string("car,car,car"));
    CHECK_EQ(join(tp.expand("auto")), std::string("auto,automobile,car"));
    CHECK_EQ(join(tp.expand("bicycle")), std::string("bicycle"));
}

void test_inverted_index() {
    const InvertedIndex idx = figure_27_4_index();
    // Figure 27.4 (p. 1042): term-document-position vectors.
    CHECK_EQ(idx.postings_as_string("example"), std::string("1:2, 1:5"));
    CHECK_EQ(idx.postings_as_string("inverted"), std::string("1:8, 2:1"));
    CHECK_EQ(idx.postings_as_string("index"), std::string("1:9, 2:2, 3:3"));
    CHECK_EQ(idx.postings_as_string("market"), std::string("3:2, 3:13"));
    // Document frequency and term frequency (p. 1041).
    CHECK_EQ(idx.document_frequency("index"), std::size_t{3});
    CHECK_EQ(idx.document_frequency("inverted"), std::size_t{2});
    CHECK_EQ(idx.document_frequency("example"), std::size_t{1});
    CHECK_EQ(idx.term_frequency("example", 1), std::size_t{2});
    CHECK_EQ(idx.term_frequency("market", 3), std::size_t{2});
    CHECK_EQ(idx.postings("market")[0].term_frequency, std::size_t{2});
    // Stopwords are not in the vocabulary (p. 1037).
    CHECK(!idx.contains_term("this"));
    CHECK(!idx.contains_term("an"));
    CHECK(!idx.contains_term("the"));
    CHECK(idx.contains_term("shows"));
    CHECK_EQ(idx.num_documents(), std::size_t{3});
    // Document lookup table (step 2, p. 1041).
    CHECK_EQ(idx.document(1).term_count, std::size_t{5});  // example shows example inverted index
    CHECK_EQ(idx.document(1).length_in_bytes, std::string("This example shows an example of an inverted index.").size());
    // Three-step search (p. 1042): vocabulary search then document information.
    CHECK_EQ(idx.vocabulary_search("Index"), std::string("index"));
    CHECK_EQ(idx.vocabulary_search("the"), std::string(""));
    CHECK_EQ(idx.retrieve_document_information("Market").size(), std::size_t{1});
    // Out-of-order insertion keeps posting lists sorted by doc id.
    InvertedIndex j;
    j.add_document(5, "alpha");
    j.add_document(2, "alpha beta");
    CHECK_EQ(j.postings_as_string("alpha"), std::string("2:1, 5:1"));
}

void test_boolean_and_query_types() {
    const InvertedIndex idx = figure_27_4_index();
    const BooleanRetrieval br(idx);
    // Section 27.2.1 (p. 1030) / 27.3.2 (pp. 1035-1036).
    CHECK_EQ(join(br.evaluate("index AND market")), std::string("3"));
    CHECK_EQ(join(br.evaluate("inverted OR market")), std::string("1,2,3"));
    CHECK_EQ(join(br.evaluate("index NOT inverted")), std::string("3"));
    CHECK_EQ(join(br.evaluate("NOT example")), std::string("2,3"));
    CHECK_EQ(join(br.evaluate("+index -market")), std::string("1,2"));
    CHECK_EQ(join(br.evaluate("(example OR market) AND index")), std::string("1,3"));
    CHECK_EQ(join(br.evaluate("example inverted")), std::string("1"));  // implicit AND
    CHECK_EQ(join(br.evaluate("example OR inverted AND market")), std::string("1"));  // AND binds tighter
    CHECK_EQ(join(BooleanRetrieval::op_and({1, 2, 3}, {2, 3, 4})), std::string("2,3"));
    CHECK_EQ(join(BooleanRetrieval::op_or({1, 3}, {2, 3})), std::string("1,2,3"));
    CHECK_EQ(join(BooleanRetrieval::op_and_not({1, 2, 3}, {2})), std::string("1,3"));
    CHECK_EQ(join(br.op_not({2})), std::string("1,3"));
    bool threw = false;
    try {
        br.evaluate("(index AND market");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    const QueryProcessor qp(idx);
    // 27.3.1 keyword (p. 1035): doc 3 has both words, then docs with one.
    CHECK_EQ(join(qp.keyword_query("index market")), std::string("3,1,2"));
    CHECK_EQ(join(qp.boolean_query("index -inverted")), std::string("3"));
    // 27.3.3 phrase (p. 1036), positions from Figure 27.4.
    CHECK_EQ(join(qp.phrase_query("inverted index")), std::string("1,2"));  // 1:8-9, 2:1-2
    CHECK_EQ(join(qp.phrase_query("market index")), std::string("3"));      // 3:2-3
    CHECK_EQ(join(qp.phrase_query("index inverted")), std::string(""));
    CHECK_EQ(join(qp.phrase_query("example of an inverted")), std::string("1"));  // 1:5 and 1:8
    CHECK_EQ(join(qp.phrase_query("To be or not to be")), std::string(""));      // all stopwords (p. 1038)
    // 27.3.4 proximity (p. 1036).
    CHECK_EQ(join(qp.proximity_query({"example", "index"}, 4)), std::string("1"));  // 1:5 and 1:9
    CHECK_EQ(join(qp.proximity_query({"example", "index"}, 3)), std::string(""));
    CHECK_EQ(join(qp.proximity_query({"index", "inverted"}, 1)), std::string("1,2"));
    CHECK_EQ(join(qp.proximity_query({"index", "market"}, 1)), std::string("3"));          // NEAR: 3:2, 3:3
    CHECK_EQ(join(qp.proximity_query({"index", "market"}, 10, true)), std::string("3"));   // AFTER: 3:3 -> 3:13
    CHECK_EQ(join(qp.proximity_query({"index", "market"}, 9, true)), std::string(""));
    CHECK_EQ(join(qp.proximity_query({"inverted", "index"}, 1, true)), std::string("1,2"));  // ADJ
    CHECK_EQ(join(qp.proximity_query({"index", "inverted"}, 1, true)), std::string(""));
    // 27.3.5 wildcard (pp. 1036-1037).
    CHECK_EQ(join(qp.expand_wildcard("inv*")), std::string("inverted"));
    CHECK_EQ(join(qp.expand_wildcard("s*")), std::string("sentiments,shows,stock,structure"));
    CHECK_EQ(join(qp.wildcard_query("s*")), std::string("1,2,3"));
    CHECK_EQ(join(qp.wildcard_query("Fin*")), std::string("3"));
    // 27.3.6 natural language (p. 1037), keyword fallback after stopword removal.
    CHECK_EQ(join(qp.natural_language_query("What is an inverted index?")), std::string("1,2,3"));
}

void test_vector_space_model() {
    // Fixed collection, N = 3 (natural log; Section 27.2.2, pp. 1031-1032):
    //   D1 apple apple banana fig  -> f: apple 2, banana 1, fig 1   (sum 4)
    //   D2 banana cherry fig       -> f: banana 1, cherry 1, fig 1  (sum 3)
    //   D3 cherry cherry date fig  -> f: cherry 2, date 1, fig 1    (sum 4)
    //   n_i: apple 1, banana 2, cherry 2, date 1, fig 3
    //   IDF: apple = date = ln 3 = 1.098612, banana = cherry = ln 1.5 = 0.405465, fig = ln 1 = 0
    InvertedIndex idx;
    idx.build({{1, "apple apple banana fig"}, {2, "banana cherry fig"}, {3, "cherry cherry date fig"}});
    const VectorSpaceModel vsm(idx);
    const double ln3 = std::log(3.0), ln15 = std::log(1.5);
    CHECK_NEAR(vsm.tf("apple", 1), 0.5, 1e-12);
    CHECK_NEAR(vsm.idf("apple"), ln3, 1e-12);
    CHECK_NEAR(vsm.idf("fig"), 0.0, 1e-12);  // in every document: log(1) = 0 (p. 1032)
    CHECK_NEAR(vsm.weight("date", 3), 0.25 * ln3, 1e-12);  // 0.274653
    CHECK_NEAR(vsm.weight("cherry", 3), 0.5 * ln15, 1e-12);  // 0.202733

    // Query "apple banana": TF_q = 1/2 each -> w_q apple = 0.549306, banana = 0.202733.
    // D1 weights: apple 0.549306, banana 0.101366, fig 0
    //   dot = 0.301737 + 0.020550 = 0.322287; |D1| = 0.558581; |q| = 0.585524
    //   cosine = 0.322287 / 0.327062 = 0.985402
    // D2 weights: banana 0.135155, cherry 0.135155, fig 0
    //   dot = 0.027400; |D2| = 0.191138 -> cosine = 0.027400 / 0.111916 = 0.244830
    // D3 shares no term -> 0, not ranked.
    const double a = 0.5 * ln3, bq = 0.5 * ln15, b1 = 0.25 * ln15, b2 = ln15 / 3.0;
    const double cos1 = (a * a + b1 * bq) / (std::sqrt(a * a + b1 * b1) * std::sqrt(a * a + bq * bq));
    const double cos2 = (b2 * bq) / (std::sqrt(2.0 * b2 * b2) * std::sqrt(a * a + bq * bq));
    CHECK_NEAR(cos1, 0.985402, 1e-5);
    CHECK_NEAR(cos2, 0.244830, 1e-5);
    const auto ranking = vsm.rank_by_cosine("apple banana");
    CHECK_EQ(ranking.size(), std::size_t{2});
    CHECK_EQ(ranking[0].first, 1);
    CHECK_NEAR(ranking[0].second, cos1, 1e-12);
    CHECK_EQ(ranking[1].first, 2);
    CHECK_NEAR(ranking[1].second, cos2, 1e-12);
    CHECK_NEAR(VectorSpaceModel::cosine(vsm.document_vector(3), vsm.query_vector("apple banana")), 0.0, 1e-12);
    CHECK_NEAR(VectorSpaceModel::cosine({{"x", 1.0}}, {{"x", 1.0}}, true), 0.5, 1e-12);  // +1 in denominator

    // rel(D_j, Q) = sum TF_ij * IDF_i (p. 1032): D1 = 0.549306 + 0.101366 = 0.650672, D2 = 0.135155.
    CHECK_NEAR(vsm.rel(1, "apple banana"), a + b1, 1e-12);
    CHECK_NEAR(vsm.rel(1, "apple banana"), 0.650672, 1e-5);
    CHECK_NEAR(vsm.rel(2, "apple banana"), b2, 1e-12);
    const auto rr = vsm.rank_by_rel("apple banana");
    CHECK_EQ(rr.size(), std::size_t{2});
    CHECK_EQ(rr[0].first, 1);

    // Rocchio (p. 1032), alpha = 1, beta = 0.75, gamma = 0.15:
    //   q = {a:1}, D_r = {{a:1,b:1}, {b:1,c:1}}, D_nr = {{c:2}}
    //   a = 1 + 0.375*1 = 1.375; b = 0.375*2 = 0.75; c = 0.375*1 - 0.15*2 = 0.075
    const TermVector qe = VectorSpaceModel::rocchio({{"a", 1.0}}, {{{"a", 1.0}, {"b", 1.0}}, {{"b", 1.0}, {"c", 1.0}}},
                                                    {{{"c", 2.0}}}, 1.0, 0.75, 0.15);
    CHECK_NEAR(qe.at("a"), 1.375, 1e-12);
    CHECK_NEAR(qe.at("b"), 0.75, 1e-12);
    CHECK_NEAR(qe.at("c"), 0.075, 1e-12);
}

void test_bm25_and_probabilistic() {
    // Okapi formula (p. 1034) with k1 = 1.2, b = 0.75, k2 = 100. dl_j in bytes:
    //   D1 "apple apple banana" 18, D2 "banana cherry" 13, D3 "cherry date fig" 15,
    //   D4 "date fig" 8, D5 "egg" 3  ->  N = 5, avdl = 57 / 5 = 11.4
    //   apple df 1: ln((5-1+0.5)/(1+0.5)) = ln 3 = 1.098612
    //   banana df 2: ln((5-2+0.5)/(2+0.5)) = ln 1.4 = 0.336472
    //   D1: K = 1.2 (0.25 + 0.75 * 18/11.4) = 1.721053
    //       apple 1.098612 * 2.2*2/(K+2) = 1.098612 * 1.182461 = 1.299066
    //       banana 0.336472 * 2.2/(K+1) = 0.336472 * 0.808511 = 0.272041   -> 1.571107
    //   D2: K = 1.2 (0.25 + 0.75 * 13/11.4) = 1.326316
    //       banana 0.336472 * 2.2/(K+1) = 0.336472 * 0.945701 = 0.318202
    //   Query term factor (k2+1) f_iq/(k2+f_iq) = 1 for f_iq = 1, 202/102 = 1.980392 for f_iq = 2.
    InvertedIndex idx;
    idx.build({{1, "apple apple banana"}, {2, "banana cherry"}, {3, "cherry date fig"}, {4, "date fig"}, {5, "egg"}});
    const BM25 bm(idx);
    CHECK_NEAR(bm.k1(), 1.2, 1e-12);
    CHECK_NEAR(bm.b(), 0.75, 1e-12);
    CHECK_NEAR(idx.average_document_length_bytes(), 11.4, 1e-12);
    CHECK_NEAR(bm.idf_component("apple"), std::log(3.0), 1e-12);
    CHECK_NEAR(bm.idf_component("banana"), std::log(1.4), 1e-12);
    CHECK_NEAR(bm.query_term_component(1), 1.0, 1e-12);
    CHECK_NEAR(bm.query_term_component(2), 202.0 / 102.0, 1e-12);

    const double K1 = 1.2 * (0.25 + 0.75 * 18.0 / 11.4), K2 = 1.2 * (0.25 + 0.75 * 13.0 / 11.4);
    const double d1_apple = std::log(3.0) * 2.2 * 2.0 / (K1 + 2.0);
    const double d1_banana = std::log(1.4) * 2.2 / (K1 + 1.0);
    const double d2_banana = std::log(1.4) * 2.2 / (K2 + 1.0);
    CHECK_NEAR(bm.okapi(1, "apple banana"), d1_apple + d1_banana, 1e-12);
    CHECK_NEAR(bm.okapi(1, "apple banana"), 1.571107, 1e-5);
    CHECK_NEAR(bm.okapi(2, "apple banana"), d2_banana, 1e-12);
    CHECK_NEAR(bm.okapi(2, "apple banana"), 0.318202, 1e-5);
    CHECK_NEAR(bm.okapi(3, "apple banana"), 0.0, 1e-12);
    CHECK_NEAR(bm.okapi(1, "apple apple banana"), d1_apple * 202.0 / 102.0 + d1_banana, 1e-12);
    CHECK_NEAR(bm.okapi(1, "apple apple banana"), 2.844701, 1e-5);
    const auto r = bm.rank("apple banana");
    CHECK_EQ(r.size(), std::size_t{2});
    CHECK_EQ(r[0].first, 1);
    CHECK_EQ(r[1].first, 2);

    // Probabilistic model (p. 1033).
    CHECK_NEAR(BM25::posterior(0.05, 0.3, 0.02), 0.75, 1e-12);
    CHECK(BM25::classify_relevant(0.05, 0.3, 0.01, 0.7));   // 0.015 > 0.007
    CHECK(!BM25::classify_relevant(0.02, 0.3, 0.01, 0.7));  // 0.006 < 0.007
    CHECK_NEAR(BM25::likelihood_ratio(0.05, 0.01), 5.0, 1e-12);
    CHECK_NEAR(BM25::naive_bayes_document_probability({0.5, 0.2, 0.1}), 0.01, 1e-12);
}

void test_evaluation() {
    // Table 27.2 (p. 1046): 10 relevant documents in total; 6 of them are retrieved.
    const std::vector<int> ranking = {10, 2, 3, 5, 17, 34, 215, 33, 45, 16};
    const std::set<int> relevant = {10, 2, 3, 215, 33, 16, 900, 901, 902, 903};
    const double p[] = {1.0, 1.0, 1.0, 0.75, 0.60, 0.50, 0.571, 0.625, 0.555, 0.60};  // as printed
    const double r[] = {0.1, 0.2, 0.3, 0.3, 0.3, 0.3, 0.4, 0.5, 0.5, 0.6};
    for (std::size_t i = 1; i <= 10; ++i) {
        CHECK_NEAR(Evaluation::ranked_precision(ranking, relevant, i), p[i - 1], 1e-3);  // book rounds to 0.1%
        CHECK_NEAR(Evaluation::ranked_recall(ranking, relevant, i), r[i - 1], 1e-12);
    }
    CHECK_NEAR(Evaluation::ranked_precision(ranking, relevant, 7), 4.0 / 7.0, 1e-12);
    // Average precision, worked example (p. 1046): (1+1+1+4/7+5/8+6/10)/6 = 79.94%; the
    // book prints 79.93% because it used 57.1% for p(7).
    CHECK_NEAR(Evaluation::average_precision_over_retrieved_relevant(ranking, relevant),
               (3.0 + 4.0 / 7.0 + 0.625 + 0.6) / 6.0, 1e-12);
    CHECK_NEAR(Evaluation::average_precision_over_retrieved_relevant(ranking, relevant), 0.7993, 2e-4);
    // The formula's denominator |D_q| = 10: 4.796429 / 10.
    CHECK_NEAR(Evaluation::average_precision(ranking, relevant), (3.0 + 4.0 / 7.0 + 0.625 + 0.6) / 10.0, 1e-12);

    // Recall/precision curve at 0%, 10%, ..., 100% (p. 1046), interpolated.
    const std::vector<double> curve = Evaluation::interpolated_precision_at_recall_levels(ranking, relevant);
    const double expect[] = {1.0, 1.0, 1.0, 1.0, 0.625, 0.625, 0.6, 0.0, 0.0, 0.0, 0.0};
    CHECK_EQ(curve.size(), std::size_t{11});
    for (std::size_t i = 0; i < 11; ++i) CHECK_NEAR(curve[i], expect[i], 1e-12);
    CHECK_EQ(Evaluation::recall_precision_points(ranking, relevant).size(), std::size_t{10});

    // Set measures (p. 1045) on the top 4 of Table 27.2: hits 3.
    const std::set<int> top4 = {10, 2, 3, 5};
    const double prec = Evaluation::precision(top4, relevant), rec = Evaluation::recall(top4, relevant);
    CHECK_NEAR(prec, 0.75, 1e-12);
    CHECK_NEAR(rec, 0.3, 1e-12);
    // F = 2pr/(p+r) = 0.45/1.05 = 0.428571 (p. 1047)
    CHECK_NEAR(Evaluation::f_score(prec, rec), 0.45 / 1.05, 1e-12);
    CHECK_NEAR(Evaluation::f_score_harmonic(prec, rec), 0.45 / 1.05, 1e-12);
    CHECK_NEAR(Evaluation::f_score(0.0, 0.0), 0.0, 1e-12);
    const ConfusionCounts c = Evaluation::classify(top4, relevant, 1000);
    CHECK_EQ(c.true_positives, std::size_t{3});
    CHECK_EQ(c.false_positives, std::size_t{1});
    CHECK_EQ(c.false_negatives, std::size_t{7});
    CHECK_EQ(c.true_negatives, std::size_t{989});
    // Whole list of Table 27.2: precision = recall = F = 0.6.
    const std::set<int> all10(ranking.begin(), ranking.end());
    CHECK_NEAR(Evaluation::precision(all10, relevant), 0.6, 1e-12);
    CHECK_NEAR(Evaluation::recall(all10, relevant), 0.6, 1e-12);
}

void test_pagerank() {
    // A = 0, B = 1, C = 2; A -> B, A -> C, B -> C, C -> A; d = 0.85 (p. 1051).
    // Book form: A = 0.15 + 0.85 C, B = 0.15 + 0.85 A/2, C = 0.15 + 0.85 (A/2 + B).
    // Solving by hand: A = 2058/1769 = 1.163369, B = 1140/1769 = 0.644432,
    //                  C = 2109/1769 = 1.192199, sum = 5307/1769 = 3 = N.
    PageRank g(3);
    g.add_link(0, 1);
    g.add_link(0, 2);
    g.add_link(0, 2);  // redundant, stored once
    g.add_link(1, 2);
    g.add_link(2, 0);
    CHECK_EQ(g.out_degree(0), std::size_t{2});
    CHECK_EQ(g.backlinks(2).size(), std::size_t{2});
    const PageRankResult book = g.compute_book_form(0.85);
    CHECK_NEAR(book.rank[0], 2058.0 / 1769.0, 1e-9);
    CHECK_NEAR(book.rank[1], 1140.0 / 1769.0, 1e-9);
    CHECK_NEAR(book.rank[2], 2109.0 / 1769.0, 1e-9);
    CHECK_NEAR(book.rank[0] + book.rank[1] + book.rank[2], 3.0, 1e-9);
    CHECK(book.iterations > 1u);
    // Probability distribution form sums to one (p. 1051): the book values divided by N.
    const PageRankResult pr = g.compute(0.85);
    CHECK_NEAR(pr.rank[0], 686.0 / 1769.0, 1e-9);
    CHECK_NEAR(pr.rank[1], 380.0 / 1769.0, 1e-9);
    CHECK_NEAR(pr.rank[2], 703.0 / 1769.0, 1e-9);
    CHECK_NEAR(pr.rank[0] + pr.rank[1] + pr.rank[2], 1.0, 1e-9);

    // Symmetric cycle 0 -> 1 -> 2 -> 3 -> 0: every page 1/4.
    PageRank cyc(4);
    for (std::size_t i = 0; i < 4; ++i) cyc.add_link(i, (i + 1) % 4);
    const PageRankResult cr = cyc.compute();
    for (std::size_t i = 0; i < 4; ++i) CHECK_NEAR(cr.rank[i], 0.25, 1e-9);

    // Dangling page 2 (0 -> 1, 0 -> 2, 1 -> 2): distribution still sums to one.
    // Hand solution with D = z spread uniformly; every page gets base = 0.05 + 0.85z/3 and
    // page 0 has no backlinks, so x = base, y = x + 0.85x/2 = 1.425x,
    // z = x + 0.85(0.5x + y) = 2.63625x; x + y + z = 1 gives x = 1/5.06125 = 0.197580,
    // y = 0.281551, z = 0.520869.
    PageRank dg(3);
    dg.add_link(0, 1);
    dg.add_link(0, 2);
    dg.add_link(1, 2);
    const PageRankResult dr = dg.compute(0.85);
    CHECK_NEAR(dr.rank[0] + dr.rank[1] + dr.rank[2], 1.0, 1e-9);
    CHECK_NEAR(dr.rank[0], 1.0 / 5.06125, 1e-9);
    CHECK_NEAR(dr.rank[1], 1.425 / 5.06125, 1e-9);
    CHECK_NEAR(dr.rank[2], 2.63625 / 5.06125, 1e-9);
    // The book form passes nothing on from a dangling page: x = 0.15, y = 0.15 + 0.85*0.075,
    // z = 0.15 + 0.85(0.075 + y); the sum is below N = 3.
    const PageRankResult db = dg.compute_book_form(0.85);
    CHECK_NEAR(db.rank[0], 0.15, 1e-9);
    CHECK_NEAR(db.rank[1], 0.15 + 0.85 * 0.075, 1e-9);
    CHECK_NEAR(db.rank[2], 0.15 + 0.85 * (0.075 + 0.15 + 0.85 * 0.075), 1e-9);
    bool threw = false;
    try {
        dg.compute(1.0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

void test_hits() {
    // 0 -> 1, 0 -> 2, 1 -> 2 (p. 1051 algorithm).
    // Iteration 1: authority = (0, 1, 2) -> (0, 1/3, 2/3); hub = (1+2, 2, 0) -> (3/5, 2/5, 0).
    // Fixed point: authority is the principal eigenvector of A^T A = [[1,1],[1,2]] on pages 1, 2,
    // i.e. (1, phi) with phi = (1 + sqrt 5)/2, normalized: (0, 1/phi^2, 1/phi) = (0, 0.381966, 0.618034);
    // hub = A a ~ (phi^2, phi, 0) -> (1/phi, 1/phi^2, 0) = (0.618034, 0.381966, 0).
    HITS h(3);
    h.add_link(0, 1);
    h.add_link(0, 2);
    h.add_link(1, 2);
    const HITSResult one = h.compute(1e-12, 1);
    CHECK_EQ(one.iterations, std::size_t{1});
    CHECK_NEAR(one.authority[0], 0.0, 1e-12);
    CHECK_NEAR(one.authority[1], 1.0 / 3.0, 1e-12);
    CHECK_NEAR(one.authority[2], 2.0 / 3.0, 1e-12);
    CHECK_NEAR(one.hub[0], 0.6, 1e-12);
    CHECK_NEAR(one.hub[1], 0.4, 1e-12);
    CHECK_NEAR(one.hub[2], 0.0, 1e-12);

    const double inv_phi = (std::sqrt(5.0) - 1.0) / 2.0, inv_phi2 = (3.0 - std::sqrt(5.0)) / 2.0;
    const HITSResult conv = h.compute();
    CHECK_NEAR(conv.authority[1], inv_phi2, 1e-9);
    CHECK_NEAR(conv.authority[2], inv_phi, 1e-9);
    CHECK_NEAR(conv.hub[0], inv_phi, 1e-9);
    CHECK_NEAR(conv.hub[1], inv_phi2, 1e-9);
    CHECK_NEAR(conv.hub[0] + conv.hub[1] + conv.hub[2], 1.0, 1e-12);
    CHECK_NEAR(conv.authority[0] + conv.authority[1] + conv.authority[2], 1.0, 1e-12);

    // Sampling component: root {1} plus pages it points to (2) and pages pointing to it (0);
    // page 3 -> 0 is outside S and page 4 is isolated, so they get 0.
    HITS big(5);
    big.add_link(0, 1);
    big.add_link(0, 2);
    big.add_link(1, 2);
    big.add_link(3, 0);
    const std::set<std::size_t> S = big.sampling_component({1});
    CHECK_EQ(S.size(), std::size_t{3});
    CHECK(S.count(0) == 1u && S.count(1) == 1u && S.count(2) == 1u);
    const HITSResult w = big.weight_propagation(S);
    CHECK_NEAR(w.authority[2], inv_phi, 1e-9);
    CHECK_NEAR(w.hub[0], inv_phi, 1e-9);
    CHECK_NEAR(w.hub[3], 0.0, 1e-12);
    CHECK_NEAR(w.authority[4], 0.0, 1e-12);
}

}  // namespace

int main() {
    test_preprocessing();
    test_inverted_index();
    test_boolean_and_query_types();
    test_vector_space_model();
    test_bm25_and_probabilistic();
    test_evaluation();
    test_pagerank();
    test_hits();
    return testing::summary("information_retrieval");
}

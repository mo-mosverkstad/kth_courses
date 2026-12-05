# Chapter 27 — Introduction to Information Retrieval and Web Search

> Elmasri & Navathe, *Fundamentals of Database Systems*, 7th ed. · Part 11: Advanced Database Models, Systems, and Applications · pp. 1021–1068
> **IV1351 relevance:** Outside the core IV1351 syllabus; inverted indexes connect to the indexing material of Chapter 17.

## At a glance

- Information retrieval (IR) is the process of retrieving documents from a collection in response to a query by a user. It deals mainly with unstructured data and with indexing, searching and retrieving from large document collections (pp. 1021–1022).
- Databases give exact answers over structured, schema-driven data; IR gives a ranked, approximate "best attempt" over unstructured data, using free-form queries and term occurrence statistics instead of metadata (pp. 1025–1026).
- Retrieval models: three statistical ones (Boolean, vector space, probabilistic) plus the semantic model. The vector space model uses TF-IDF weights and cosine similarity; the probabilistic model leads to the BM25 (Okapi) score (pp. 1029–1035).
- Documents are preprocessed (stopword removal, stemming, thesaurus, case/hyphen handling, information extraction) and stored in an inverted index that maps each vocabulary term to the documents and positions where it occurs (pp. 1037–1042).
- Effectiveness is measured with recall, precision, average precision, recall/precision curves and the F-score; high precision usually costs recall and vice versa (pp. 1044–1047).
- Web search adds link analysis (PageRank, HITS), Web content and usage analysis, and newer trends such as faceted search, social search, topic modeling (LDA) and question answering (pp. 1047–1063).

## Section by section

### 27.1 Information Retrieval (IR) Concepts

- 27.1.1 Introduction to Information Retrieval (pp. 1022–1025)
  - Structured example: HOUSES(Lot#, Address, Square_footage, Listed_price). Unstructured counterpart: home-buying contracts with fixed clauses, variable text and inspection pictures. Unstructured information has no well-defined formal model and language for representation and reasoning; it relies on natural language understanding (p. 1022).
  - Salton's definition: IR is "the discipline that deals with the structure, analysis, organization, storage, searching, and retrieval of information"; the book adds: for unstructured documents, to satisfy a user's information need (pp. 1022–1023).
  - IR does not tie the user to a query language or require knowledge of the schema; the need is given as a free-form search request (keyword search query) (p. 1023).
  - Characterising dimensions: types of users (expert vs layperson; Human-Computer Information Retrieval), types of data (domain-specific or vertical IR systems vs the generic Web), types of information need (navigational, informational, transactional), and levels of scale (Web, enterprise intranet search, desktop search, peer-to-peer) (pp. 1023–1025).
  - Herbert Simon: "a wealth of information creates a poverty of attention", giving IR a high noise-to-signal ratio (p. 1024).
- 27.1.2 Databases and IR Systems: A Comparison (pp. 1025–1026)
  - IR has no fixed data model; it views documents through a scheme such as the vector space model. Queries are keywords or natural language phrases; results are lists of document ids, text pieces, multimedia objects or links (p. 1025).
  - A database result is exact (possibly empty); an IR answer is the system's best attempt at the most relevant information, based on data values and occurrence frequencies rather than metadata (pp. 1025–1026). See Table 27.1 under Highlights.
- 27.1.3 A Brief History of IR (pp. 1026–1027)
  - 1950s: H. P. Luhn proposed words and their frequency counts as indexing units and word overlap as the retrieval criterion. Storing text was easy; selective retrieval was hard (p. 1026).
  - 1960s: SMART adopted the inverted file organization based on keywords and weights (Section 17.6.4); sequential organization was too slow (p. 1026).
  - TREC was launched by NIST in 1992 (TIPSTER program) to evaluate IR methods. A search engine applies IR to large-scale collections; its crawler discovers, analyses and indexes new documents. PubMed covers over 24 million abstracts (pp. 1026–1027).
- 27.1.4 Modes of Interaction in IR Systems (pp. 1027–1028)
  - A query is a set of terms (keywords) specifying an information need, or a natural language question (p. 1027).
  - Retrieval extracts relevant information through a query; browsing is exploratory navigation through related documents, with a need that may not be defined a priori (the 'Atlanta' → 'Georgia Tech' → 'Athletics' → football schedule example). Hyperlinks support browsing; anchor texts label hyperlinks (p. 1027).
  - Web search combines both. Engines keep an inverted index of pages and rank results in descending order of relevance (p. 1028).
- 27.1.5 Generic IR Pipeline (pp. 1028–1029)
  - Statistical approaches break documents into words, phrases or n-grams, then count, weight and compare them with the query (Boolean, vector space, probabilistic). Semantic approaches use knowledge at syntactic, lexical, sentential, discourse and pragmatic levels, usually plus statistics (p. 1028).
  - Figure 27.1: offline preprocessing, modeling and indexing; online query formation, query processing, searching mechanism, document retrieval and relevance feedback (pp. 1028–1029).
  - Figure 27.2: a document-term matrix is inverted into a term-document index; the query is compared, results ranked and fetched, and feedback drives query modification and expansion (pp. 1028–1030).

### 27.2 Retrieval Models

- 27.2.1 Boolean Model (p. 1030)
  - Documents are sets of terms; queries use AND, OR, NOT. Relevance is binary, giving exact-match retrieval with no ranking; term frequency and proximity are ignored. Easy to combine with metadata (date, author, type) (p. 1030).
- 27.2.2 Vector Space Model (pp. 1031–1033)
  - Each document is an n-dimensional vector, one dimension per term, holding Boolean values or weights. Features are the subset of terms deemed most relevant; their selection is independent of the model (p. 1031).
  - The query is also a vector. The similarity function is not part of the model, but cosine similarity is common: a smaller angle means cosine closer to 1 (p. 1031).
  - Weights use TF or TF-IDF: good terms are frequent in the document (high TF) but occur in few documents (high IDF). Web engines approximate IDF from a sample (pp. 1031–1032).
  - A term in all documents has ni = N, so IDF = log(1) = 0; a 1 is commonly added to denominators to prevent division by zero. Relevance can also be the sum of TF-IDF values of the query terms (a dot product) (p. 1032).
  - Rocchio: relevance feedback that adds terms of relevant documents with positive weight and of nonrelevant ones with negative weight; α, β, γ tuned by trial and error (pp. 1032–1033).
- 27.2.3 Probabilistic Model (pp. 1033–1034)
  - Ranks by estimated probability of relevance (Robertson's probability ranking principle), using Bayes' rule and the likelihood ratio P(D|R)/P(D|NR), estimated per term under the term independence (naive Bayes) assumption (p. 1033).
  - BM25 (Best Match 25) evolved from the Okapi system and adds query and document term weights (p. 1034).
- 27.2.4 Semantic Model (pp. 1034–1035)
  - Matches on concepts rather than index terms: morphological analysis (roots, affixes, parts of speech), syntactic analysis (phrases), semantic analysis (ambiguity, synonyms) (p. 1034).
  - Needs knowledge bases and AI techniques: Cyc (15.94 million assertions of commonsense knowledge) and WordNet (over 117,000 concepts) (p. 1035).

### 27.3 Types of Queries in IR Systems

- Index keywords (words, phrases, dates, authors, document types) form the inverted index; operators enrich the query language (p. 1035).
- 27.3.1 Keyword Queries: implicitly ANDed ('database concepts' ranks documents with both words first, but also returns documents with one); stopwords may be removed; order ignored; supported by all models (p. 1035).
- 27.3.2 Boolean Queries: AND, OR, NOT, ( ), + (AND, requires the term), − (AND NOT, excludes it). Exact match by Boolean algebra, no ranking; systems support restricted versions (pp. 1035–1036).
- 27.3.3 Phrase Queries: a quoted word sequence such as 'conceptual database design'; needs phrases or positions in the index because term order is lost; a restricted form of proximity search (p. 1036).
- 27.3.4 Proximity Queries: NEAR, ADJ, AFTER or a maximum distance; well supported by vector space models that keep positions, but expensive and better for small collections than the Web (p. 1036).
- 27.3.5 Wildcard Queries: usually trailing ('data*' → data, database, datapoint, dataset); rare in Web engines; not supported directly by retrieval models; Lucene expands them into a large Boolean query (pp. 1036–1037).
- 27.3.6 Natural Language Queries: shallow semantic parsing or reformulation; definition and factoid questions are easier thanks to cues like 'defined as'; semantic models can support them (p. 1037).

### 27.4 Text Preprocessing

- 27.4.1 Stopword Removal (pp. 1037–1038)
  - Very common words that seldom add meaning; words in 80% or more of documents are typically stopwords. By decreasing AP89 frequency: the, of, to, a, and, in, said, for, that, was, on, he, is, with, at, by, it. The first six cover 20% of words, the top 50 cover 40% (p. 1037).
  - Removed before indexing, shrinking the index by about 40% or more; can hurt recall for 'To be or not to be', so many engines keep query stopwords (p. 1038).
- 27.4.2 Stemming (p. 1038)
  - A stem is the word after trimming suffix and prefix: 'comput' for computer, computing, computable, computation. Porter's stemmer simplifies Lovins' technique to about 60 rules (from 260 suffix patterns) in ordered sets. Gives a smaller index and higher recall, possibly at the cost of precision (p. 1038).
- 27.4.3 Utilizing a Thesaurus (pp. 1038–1039)
  - A precompiled list of domain concepts with main words, synonyms and related words; gives a standard vocabulary and raises recall, complicated by context-dependent meanings (p. 1038).
  - UMLS: biomedical metathesaurus plus a semantic network (Figure 27.3, "Biologic Function" hierarchy). WordNet: manually built synsets for nouns, verbs, adjectives and adverbs linked by "is-a" and other relations; a controlled vocabulary (pp. 1038–1039).
- 27.4.4 Other Preprocessing Steps: Digits, Hyphens, Punctuation Marks, Cases (pp. 1039–1040)
  - Digits, dates, e-mails and URLs may be removed, but Web engines index them as metadata. Hyphens are handled by heuristics: Lucene's StandardTokenizer splits on hyphens unless the token contains a number (AK-47). Search is usually case-insensitive; many steps are language specific (pp. 1039–1040).
- 27.4.5 Information Extraction (p. 1040)
  - Extracting structured content (noun phrases, facts, events, people, places, relationships), also called named entity recognition, with rules, thesauri, regular expressions, grammars or probabilistic methods (p. 1040).

### 27.5 Inverted Indexing

- Sequential scanning only suits small collections; IR systems build an inverted index made of vocabulary (distinct terms) and document information (doc ids, counts, offsets) (p. 1040).
- Terms can be words, phrases, n-grams, entities, links, names, dates or descriptors. Weights (often normalised TF-IDF, sometimes boosting title terms) estimate how well a term distinguishes a document (p. 1041).
- Construction steps, the Figure 27.4 example and the three-step search are under Highlights (pp. 1041–1042).
- 27.5.1 Introduction to Lucene (pp. 1043–1044)
  - Open source Java indexing/search engine; Solr builds on it with Web interfaces, faceted search and PDF/HTML processing (pp. 1043–1044).
  - A Lucene document is a set of fields (loosely like columns) of type binary, numeric or text; text becomes token streams via tokenizers and filters (StandardTokenizer, WhitespaceTokenizer, stemming, lemmatization) (p. 1043).
  - Search uses the vector space model with TF-IDF variants; supports wildcard, exact, Boolean, proximity and range queries; norms are precomputed at index time to speed up scoring (p. 1043).

### 27.6 Evaluation Measures of Search Relevance

- Topical relevance: how well the result's topic matches the query's. User relevance: the "goodness" of a result for the user's need, including perception, context, timeliness and task. Web IR produces rankings, not binary decisions (p. 1044).
- 27.6.1 Recall and Precision: based on binary relevance; defined via the TP/FP/FN/TN sets of Figure 27.5, and per rank position as r(i) and p(i); Table 27.2 shows recall rising monotonically while precision fluctuates (pp. 1044–1046).
- 27.6.2 Average Precision: one value per query from the precision at each relevant document; good algorithms often have high top-k average precision for small k with low recall (p. 1046).
- 27.6.3 Recall/Precision Curve: recall on the x-axis, precision on the y-axis, usually at recall levels 0%, 10%, ... 100%; negative slope (p. 1046).
- 27.6.4 F-Score: the harmonic mean of precision and recall; biased toward the smaller value, so both must be high (pp. 1046–1047).

### 27.7 Web Search and Analysis

- Engines (Google, Bing, Yahoo!) crawl, index and keep indexes current, and use link analysis. Other kinds: human-powered directories, vertical search engines (topic-specific), metasearch engines (aggregate other engines). Digital libraries (catalogs, Google Scholar, OPACs) are another source (pp. 1047–1048).
- 27.7.1 Web Analysis and Its Relationship to Information Retrieval (pp. 1048–1049)
  - Web analysis discovers useful information from the Web. Goals: finding relevant information (precision is low; recall cannot be determined because not all pages are indexed, and users look only at the top few results), personalization, and finding information of social value (social capital) (pp. 1048–1049).
  - Three categories: Web structure analysis (hyperlinks), Web content analysis (page contents), Web usage analysis (usage logs) (p. 1049).
- 27.7.2 Web Structure Analysis (pp. 1049–1050)
  - A hyperlink has a destination page and an anchor text; anchor texts are implicit endorsements. Redundant links (such as to the homepage) must be removed. A hub links to many authorities on a topic; a good authority is pointed to by many good hubs and a good hub points to many good authorities (pp. 1049–1050).
- 27.7.3 Analyzing the Link Structure of Web Pages (pp. 1050–1051)
  - Supports navigation, schema comparison and structure-based classification/clustering. PageRank (Google) and HITS (Kleinberg) are under Highlights (pp. 1050–1051).
- 27.7.4 Web Content Analysis (pp. 1051–1053)
  - Structured data extraction: hand-written wrappers, per-site extraction programs (do not scale), wrapper induction from labeled pages, and automatic wrapper generation (p. 1052).
  - Web information integration: query interface integration for the deep Web (pages created dynamically by database searches, hidden from crawlers) and schema matching (such as a global health record) (p. 1052).
  - Ontology-based information integration: single global ontology (such as UMLS) or multiple source ontologies; also concept hierarchies for grouping results and removing noise (ads, navigation panels) before classification (pp. 1052–1053).
- 27.7.5 Approaches to Web Content Analysis (pp. 1053–1054)
  - Agent based (IR view): intelligent Web agents, information filtering/categorization, personalized Web agents. Database based (DB view): model the Web as a database, for example with the Object Exchange Model (OEM, a labeled graph of objects with ids and atomic or complex values), multilevel databases and SQL-like Web query systems (pp. 1053–1054).
- 27.7.6 Web Usage Analysis (pp. 1054–1056)
  - Phases: preprocessing (usage, content, structure; page views), pattern discovery (statistics, association rules, usage and page clustering, classification, sequential patterns, dependency modeling), pattern analysis (SQL, OLAP on a warehouse, visualisation). Unlike market-basket analysis, page access order matters (pp. 1055–1056).
- 27.7.7 Practical Applications of Web Analysis (p. 1057)
  - Web analytics (performance against KPIs), Web spamming detection (deliberate manipulation of rankings), Web security (intrusion and denial-of-service patterns in logs), Web crawlers (copy pages for indexing, validate links; misused to harvest e-mail addresses) (p. 1057).

### 27.8 Trends in Information Retrieval

- 27.8.1 Faceted Search: navigation by filtering along three or more facets; a facet's properties should be mutually exclusive and exhaustive (art example: artist, era, type, country, media, collection). Unlike a fixed taxonomy, users follow many facet orderings (Flamenco, Amazon, Expedia) (pp. 1057–1058).
- 27.8.2 Social Search: collaborative search (co-located, remote, social and expertise networks, collective intelligence); groups supply answers, meta-knowledge and validation; guided participation co-constructs knowledge (pp. 1058–1059).
- 27.8.3 Conversational Information Access: agents listen to conversations and extract intent, using speaker identification, keyword spotting, speech recognition and discourse analysis (p. 1059).
- 27.8.4 Probabilistic Topic Modeling: unsupervised; documents are mixtures of topics (proportions sum to 1) and topics are distributions over words (Figure 27.6). LDA is a generative model with Dirichlet priors fitted by Gibbs sampling (pp. 1059–1061).
- 27.8.5 Question Answering Systems: driven by Siri, Cortana and IBM Watson. Question types: factoid, list, definition, opinion. Pipeline: question analysis (shallow semantic parsing, focus detection, answer type classification, NER, co-reference resolution), query generation, search (Google, Bing, Lucene, Indri), candidate answer generation (surface pattern or structural matching), answer scoring (pp. 1061–1063).

### 27.9 Summary

- DBMSs handle structured data well, while fast-growing unstructured data is reached mainly through IR systems such as Web search engines. The chapter covered models, query types, preprocessing, inverted indexes, evaluation, Web analysis and current trends (pp. 1063–1064).

## Key terms

| Term | Meaning |
|---|---|
| Information retrieval (IR) | Retrieving documents from a collection in response to a user query (p. 1022) |
| IR vs databases | Unstructured data, free-form queries, ranked approximate results versus structured data, schemas, exact answers (p. 1025) |
| Structured vs unstructured data | Data with a formal model and language versus data understood through natural language (p. 1022) |
| Navigational / informational / transactional | Find a specific site / learn about a topic / reach a site to transact (p. 1024) |
| Boolean model | Term sets, AND/OR/NOT queries, binary exact-match relevance, no ranking (p. 1030) |
| Vector space model | Documents and queries as term-weight vectors compared by a similarity function (p. 1031) |
| TF-IDF | Weight = normalised term frequency × log(N / ni) (pp. 1031–1032) |
| Cosine similarity | Cosine of the angle between document and query vectors (p. 1031) |
| Probabilistic model | Ranks by probability of relevance via Bayes' rule and P(D\|R)/P(D\|NR) (p. 1033) |
| BM25 (Okapi) | Probabilistic ranking score with parameters k1, b, k2 and length normalisation (p. 1034) |
| Semantic model | Concept-level matching through morphological, syntactic, semantic analysis (p. 1034) |
| Keyword query | Terms implicitly ANDed, order usually ignored (p. 1035) |
| Phrase query | Exact quoted word sequence; needs positions (p. 1036) |
| Proximity query | Terms within a given distance or order (NEAR, ADJ, AFTER) (p. 1036) |
| Wildcard query | Pattern match, usually trailing, such as data* (p. 1036) |
| Natural language query | Question or narrative interpreted by the system (p. 1037) |
| Stopword removal | Dropping very frequent function words before indexing (p. 1037) |
| Stemming | Reducing word forms to a common stem (Porter's stemmer) (p. 1038) |
| Thesaurus | Domain concepts with synonyms and related words (UMLS, WordNet) (p. 1038) |
| Inverted index | Attaches each distinct term to the list of documents containing it (p. 1041) |
| Posting list | Per-term document information: doc ids, counts, positions (pp. 1040–1041) |
| Precision | \|Hits\| / \|Retrieved\| (p. 1045) |
| Recall | \|Hits\| / \|Relevant\| (p. 1045) |
| Average precision | Mean precision at the relevant documents in a ranking (p. 1046) |
| F-score | Harmonic mean of precision and recall, 2pr/(p + r) (p. 1047) |
| Recall-precision curve | Precision against recall levels 0–100%; slopes down (p. 1046) |
| Relevance feedback | User judgements used to modify and expand the query, such as Rocchio (pp. 1029, 1032) |
| Web search / crawling | Engines crawl, copy and index pages to answer queries (pp. 1027, 1057) |
| Link analysis | Using hyperlink structure to judge page importance and authority (p. 1047) |
| PageRank | Query-independent importance from the ranks of backlinks; random surfer model (pp. 1050–1051) |
| HITS hubs and authorities | Hubs point to good authorities; authorities are pointed to by good hubs (pp. 1050–1051) |
| Web structure / content / usage mining | Knowledge from hyperlinks / page contents / usage logs (p. 1049) |
| Ontology-based IR (integration) | Using formal ontologies, single or multiple, to combine heterogeneous sources (pp. 1052–1053) |
| Faceted search | Navigation by filtering along multiple facets (pp. 1057–1058) |
| Question answering | Answering natural language questions via analysis, query generation, search, candidates, scoring (pp. 1061–1063) |

## Highlights — must know

### Databases versus IR systems (Table 27.1, p. 1025)

| Databases | IR systems |
|---|---|
| Structured data | Unstructured data |
| Schema driven | No fixed schema; various data models (e.g., vector space model) |
| Relational (or object, hierarchical, network) model predominant | Free-form query models |
| Structured query model | Rich data operations |
| Rich metadata operations | Search request returns list or pointers to documents |
| Query returns data | Results based on approximate matching and measures of effectiveness (may be imprecise and ranked) |
| Results based on exact matching (always correct) | |

### Retrieval models and formulas

Cosine similarity and TF-IDF (pp. 1031–1032):

```
                       sum_{i=1..|V|} ( w_ij * w_iq )
cosine(d_j, q) = ------------------------------------------------------------
                 sqrt( sum_{i=1..|V|} w_ij^2 ) * sqrt( sum_{i=1..|V|} w_iq^2 )

TF_ij = f_ij / sum_{i=1..|V|} f_ij        IDF_i = log( N / n_i )        w_ij = TF_ij * IDF_i
rel(D_j, Q) = sum_{i in Q} TF_ij * IDF_i

w_ij, w_iq = weight of term i in document j / in query q;  |V| = number of features
f_ij = occurrences of term i in D_j;  N = documents in collection;  n_i = documents containing term i
```

Rocchio relevance feedback (p. 1032) and probabilistic model (p. 1033):

```
q_e = alpha*q + (beta/|D_r|) * sum_{d_r in D_r} d_r  -  (gamma/|D_nr|) * sum_{d_nr in D_nr} d_nr

P(R|D) = P(D|R) * P(R) / P(D)          P(NR|D) = P(D|NR) * P(NR) / P(D)
relevant if P(D|R) * P(R) > P(D|NR) * P(NR);   score = P(D|R) / P(D|NR)
```

BM25 / Okapi score as the book presents it (p. 1034):

```
okapi(d_j, q) = sum_{t_i in q, d_j}  ln( (N - df_i + 0.5) / (df_i + 0.5) )
                  * ( (k1 + 1) * f_ij ) / ( k1 * (1 - b + b * dl_j / avdl) + f_ij )
                  * ( (k2 + 1) * f_iq ) / ( k2 + f_iq )

f_ij, f_iq = raw count of t_i in d_j / in q;   df_i = documents containing t_i
dl_j = length of d_j (bytes);  avdl = average length;  k1 1.0–2.0, b usually 0.75, k2 1–1,000
```

### Query types (pp. 1035–1037)

| Query type | Example | Notes |
|---|---|---|
| Keyword | database concepts | Implicit AND, order ignored, all models |
| Boolean | AND, OR, NOT, ( ), +term, −term | Exact match, no ranking |
| Phrase | "conceptual database design" | Needs positions or indexed phrases |
| Proximity | NEAR, ADJ, AFTER, max distance | Costly; suits smaller collections |
| Wildcard | data* | Rare on the Web; Lucene expands to a Boolean query |
| Natural language | definition and factoid questions | Semantic models; active research |

### Text preprocessing steps (pp. 1037–1040)

1. Stopword removal: the, of, to ...; index shrinks by about 40%; beware 'To be or not to be'.
2. Stemming: computer, computing, computation → 'comput'; more recall, possibly less precision.
3. Thesaurus: map synonyms to concepts (UMLS, WordNet); raises recall.
4. Digits, hyphens, punctuation, case: system-specific rules; usually case-insensitive.
5. Information extraction: named entities, facts, relationships.

### Inverted index construction (pp. 1041–1042)

1. Break documents into vocabulary terms by tokenizing, cleansing, removing stopwords, stemming and/or using a thesaurus.
2. Collect document statistics and store them in a document lookup table.
3. Invert the document-term stream into a term-document stream with term frequencies, positions and weights.

Book example (Figure 27.4, p. 1042), postings as doc:position:

```
Doc 1: "This example shows an example of an inverted index."
Doc 2: "Inverted index is a data structure for associating terms to documents."
Doc 3: "Stock market index is used for capturing the sentiments of the financial market."

example   1:2, 1:5          index    1:9, 2:2, 3:3
inverted  1:8, 2:1          market   3:2, 3:13
```

Searching (p. 1042): (1) vocabulary search per query term (B+-tree variants or hashing); (2) retrieve each term's document information; (3) manipulate it to apply the query logic (prefix, range, context, proximity).

### Evaluation measures (pp. 1044–1047)

```
Recall    = |Hits| / |Relevant|            Precision = |Hits| / |Retrieved|

Ranked, at position i (S_i = relevant docs among d_1..d_i; D_q = relevant docs for q):
  r(i) = |S_i| / |D_q|                      p(i) = |S_i| / i

Average precision:  P_avg = sum_{d_i in D_q} p(i) / |D_q|

F-score:  1/F = (1/p + 1/r) / 2    =>    F = 2pr / (p + r)
```

Table 27.2 (p. 1046), 10 relevant documents in total:

| Rank i | Doc | Relevant | Precision(i) | Recall(i) |
|---|---|---|---|---|
| 1 | 10 | Yes | 1/1 = 100% | 10% |
| 2 | 2 | Yes | 2/2 = 100% | 20% |
| 3 | 3 | Yes | 3/3 = 100% | 30% |
| 4 | 5 | No | 3/4 = 75% | 30% |
| 5 | 17 | No | 3/5 = 60% | 30% |
| 6 | 34 | No | 3/6 = 50% | 30% |
| 7 | 215 | Yes | 4/7 = 57.1% | 40% |
| 8 | 33 | Yes | 5/8 = 62.5% | 50% |
| 9 | 45 | No | 5/9 = 55.5% | 50% |
| 10 | 16 | Yes | 6/10 = 60% | 60% |

- Worked average precision: (P(1) + P(2) + P(3) + P(7) + P(8) + P(10)) / 6 = 79.93%, using only the relevant documents in the list (p. 1046).
- Trade-off: more results raise recall but risk lowering precision; whether to tune for precision or recall depends on the application (pp. 1045, 1047).

### Web search and analysis (pp. 1050–1051)

PageRank: a page ranks high if the sum of the ranks of its backlinks is high; a link from a credible page counts more. Random surfer (Markov) model; query independent; all PageRanks sum to one.

```
P(A) = (1 - d) + d * ( P(T1)/C(T1) + P(T2)/C(T2) + ... + P(Tn)/C(Tn) )

T1..Tn = pages pointing to A;  C(X) = outgoing links of X;  d = damping factor, 0 < d < 1, usually 0.85
```

HITS (Kleinberg): a sampling component builds a focused set S (small, rich in relevant pages, containing most of the strongest authorities); weight propagation then iterates:

```
initialise hub(p) = authority(p) = 1 for all p in S
repeat until convergence:
    authority(p) = sum of hub(q)       over pages q pointing to p
    hub(p)       = sum of authority(q) over pages q pointed to by p
    normalise: sum of hubs in S = 1, sum of authorities in S = 1
```

### Trends (pp. 1057–1063)

- Faceted search, social search, conversational information access, probabilistic topic modeling (LDA, Gibbs sampling), and question answering systems (factoid, list, definition, opinion questions; five-stage pipeline).

## Illustrations

Inverted index: vocabulary terms mapped to posting lists (Figure 27.4, p. 1042):

```
 Vocabulary            Posting lists (doc:position)
+-----------+
| example   |----->  [1:2] -> [1:5]
| index     |----->  [1:9] -> [2:2] -> [3:3]
| inverted  |----->  [1:8] -> [2:1]
| market    |----->  [3:2] -> [3:13]
+-----------+
 (looked up via B+-tree or hashing)
```

Retrieved versus relevant sets (Figure 27.5, p. 1045):

```
+------------------------- whole collection -------------------------+
|      +-------- Retrieved --------+                                 |
|      |   FP          +-----------+-----------+                     |
|      | false alarms  |    TP     |    FN     |                     |
|      |               |   hits    |  misses   |                     |
|      +---------------+-----------+           |                     |
|                      +------ Relevant -------+                     |
|   TN = correct rejections (neither retrieved nor relevant)         |
+--------------------------------------------------------------------+
Precision = TP / (TP + FP)        Recall = TP / (TP + FN)
```

## Common pitfalls

- Treating IR results like database results: IR answers are approximate and ranked, not exact and always correct (p. 1025).
- Forgetting that a term in every document gets IDF = log(1) = 0, and that denominators need a 1 added to avoid division by zero (p. 1032).
- Assuming preprocessing always helps: stopword removal breaks 'To be or not to be', and stemming raises recall possibly at the cost of precision (p. 1038).
- Mixing up precision and recall: precision divides hits by what was retrieved, recall by what is relevant. On the Web recall cannot really be determined (pp. 1045, 1048).
- Thinking PageRank depends on the query: it is query-independent and built from backlinks, not forward links (pp. 1050–1051).
- Swapping hubs and authorities: authority sums the hub values of pages pointing in; hub sums the authority values of pages pointed to (p. 1051).

## Self-check

1. Name four differences between databases and IR systems from Table 27.1.
2. Why does a term that appears in every document contribute nothing under TF-IDF?
3. What are the three steps of inverted index construction, and what does the posting "1:5" for 'example' mean in Figure 27.4?
4. In Table 27.2, what are precision and recall at rank 4, and why does recall never decrease down the list?
5. Write the F-score formula. Why is it biased toward the smaller of p and r?
6. In the PageRank formula, what are d and C(T)?
7. In HITS, how is a page's authority value computed in each iteration?
8. Why is phrase search impossible with a plain inverted keyword index?

<details><summary>Answers</summary>

1. Structured vs unstructured data; schema driven vs no fixed schema; structured vs free-form query model; query returns data vs list or pointers to documents; exact matching vs approximate, ranked matching (p. 1025).
2. Then ni = N, so IDF = log(N/N) = log(1) = 0, nullifying its weight (p. 1032).
3. Tokenize and clean into vocabulary terms (stopwords, stemming, thesaurus); collect document statistics in a lookup table; invert the document-term stream into a term-document stream with frequencies, positions and weights. "1:5" means document 1, position 5 (pp. 1041–1042).
4. Precision 3/4 = 75%, recall 3/10 = 30%. Recall counts relevant documents seen so far against a fixed total, so it can only stay or rise (pp. 1045–1046).
5. F = 2pr/(p + r), the harmonic mean; it lies closer to the smaller of the two numbers, so both must be high for a high F (p. 1047).
6. d is the damping factor (0 < d < 1, usually 0.85); C(T) is the number of outgoing links of page T (p. 1051).
7. Authority = sum of the hub values of all pages pointing to it, then normalised so all authorities in S sum to 1 (p. 1051).
8. The index loses the relative order of terms; phrases must be indexed or word positions stored (p. 1036).

</details>

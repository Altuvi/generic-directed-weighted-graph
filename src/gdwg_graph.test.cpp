#include "gdwg_graph.h"

#include <catch2/catch.hpp>

TEST_CASE("basic test") {
	auto g = gdwg::Graph<int, std::string>{};
	auto n = 5;
	g.insert_node(n);
	CHECK(g.is_node(n));
}

TEST_CASE("Graph Extractor function") {
	using Graph = gdwg::Graph<int, int>;
	auto const v = std::vector<std::tuple<int, int, std::optional<int>>>{
	    {4, 1, -4},
	    {3, 2, 2},
	    {2, 4, std::nullopt},
	    {2, 4, 2},
	    {2, 1, 1},
	    {4, 1, std::nullopt},
	    {6, 2, 5},
	    {6, 3, 10},
	    {1, 5, -1},
	    {3, 6, -8},
	    {4, 5, 3},
	    {5, 2, std::nullopt},
	};

	auto g = Graph{};
	for (const auto& [from, to, weight] : v) {
		g.insert_node(from);
		g.insert_node(to);
		if (weight.has_value()) {
			g.insert_edge(from, to, weight.value());
		}
		else {
			g.insert_edge(from, to);
		}
	}
	g.insert_node(64);

	auto out = std::ostringstream{};
	out << g;
	auto const expected_output = std::string_view(
	    R"(1 (
  1 -> 5 | W | -1
)
2 (
  2 -> 1 | W | 1
  2 -> 4 | U
  2 -> 4 | W | 2
)
3 (
  3 -> 2 | W | 2
  3 -> 6 | W | -8
)
4 (
  4 -> 1 | U
  4 -> 1 | W | -4
  4 -> 5 | W | 3
)
5 (
  5 -> 2 | U
)
6 (
  6 -> 2 | W | 5
  6 -> 3 | W | 10
)
64 (
)
)");
	CHECK(out.str() == expected_output);
}

TEST_CASE("Constructors") {
	using Graph = gdwg::Graph<std::string, int>;

	SECTION("Default constructor") {
		auto g = Graph{};

		CHECK(g.empty());
		CHECK(g.nodes().empty());
		CHECK(g.begin() == g.end());
	}

	SECTION("Initializer list constructor") {
		auto g1 = Graph{"A", "B", "C"};

		CHECK(g1.is_node("A"));
		CHECK(g1.is_node("B"));
		CHECK(g1.is_node("C"));
		CHECK(!g1.is_node("D"));
		CHECK(g1.nodes().size() == 3);

		// Test with duplicates in list
		auto g2 = Graph{"A", "B", "A"};
		CHECK(g2.nodes().size() == 2);
	}

	SECTION("Iterator-range constructor") {
		auto v = std::vector<std::string>{"X", "Y", "Z"};
		auto g = Graph(v.begin(), v.end());

		CHECK(g.is_node("X"));
		CHECK(g.is_node("Y"));
		CHECK(g.is_node("Z"));
		CHECK(!g.is_node("A"));
		CHECK(g.nodes().size() == 3);
	}

	SECTION("Copy constructor") {
		auto g_source = Graph{};
		g_source.insert_node("A");
		g_source.insert_node("B");
		g_source.insert_node("C");
		g_source.insert_edge("A", "B", 1);
		g_source.insert_edge("B", "C", 2);

		// Create copy
		auto g_copy = Graph(g_source);

		CHECK(g_copy == g_source);

		// Check graphs are independent
		g_source.erase_edge("A", "B", 1);
		g_source.insert_node("D");

		// Copy should not have changed
		CHECK(g_copy.is_connected("A", "B"));
		CHECK(!g_copy.is_node("D"));
		CHECK(g_copy != g_source);

		// Check copying an empty graph
		auto g_empty = Graph{};
		auto g_empty_copy = Graph(g_empty);
		CHECK(g_empty_copy.empty());
		CHECK(g_empty_copy == g_empty);
	}

	SECTION("Move constructor") {
		auto g_source = Graph{};
		g_source.insert_node("A");
		g_source.insert_node("B");
		g_source.insert_node("C");
		g_source.insert_edge("A", "B", 1);

		auto expected_nodes = g_source.nodes();
		auto num_edges = std::distance(g_source.begin(), g_source.end());

		auto g_moved = Graph(std::move(g_source));

		CHECK(g_moved.nodes() == expected_nodes);
		CHECK(std::distance(g_moved.begin(), g_moved.end()) == num_edges);
		CHECK(g_moved.is_connected("A", "B"));

		CHECK(g_source.empty());
		CHECK(g_source.nodes().empty());
	}

	SECTION("Copy Assignment") {
		auto g1 = Graph{};
		g1.insert_node("A");
		g1.insert_node("B");
		g1.insert_node("C");
		g1.insert_edge("A", "B");
		g1.insert_edge("A", "C", 1);

		auto g2 = Graph{};
		g2.insert_node("x");
		g2.insert_node("y");
		g2.insert_edge("x", "y", 5);

		g2 = g1;
		CHECK(g2 == g1);

		// Check for independence
		g1.insert_node("D");
		CHECK(!g2.is_node("D"));
		CHECK(g2 != g1);

		// Check self assignment
		auto g_self = Graph{"1", "2", "3"};
		g_self.insert_edge("1", "3", 2);
		g_self = g_self;
		CHECK(g_self.is_node("1"));
		CHECK(g_self.is_node("2"));
		CHECK(g_self.is_node("3"));
		CHECK(g_self.is_connected("1", "3"));
	}

	SECTION("Move Assignment") {
		auto g1 = Graph{"A", "B"};
		g1.insert_edge("A", "B");
		auto g1_nodes = g1.nodes();

		auto g2 = Graph{"ok"};

		g2 = std::move(g1);

		CHECK(g2.nodes() == g1_nodes);
		CHECK(g2.is_connected("A", "B"));

		CHECK(g1.empty());

		// Check self-assignment
		auto g_self = Graph{"hello"};
		g_self.insert_edge("hello", "hello", 1);
		g_self = std::move(g_self);
		CHECK(g_self.is_connected("hello", "hello"));
	}
}

TEST_CASE("Edge Class Hierarchy") {
	using W_Edge = gdwg::WeightedEdge<std::string, int>;
	using UW_Edge = gdwg::UnweightedEdge<std::string, int>;

	SECTION("WeightedEdge") {
		auto edge = W_Edge{"A", "B", 10};

		// print_edge() formatting
		CHECK(edge.print_edge() == "A -> B | W | 10");

		// get_weight()
		CHECK(edge.is_weighted());
		CHECK(edge.get_weight().has_value());
		CHECK(edge.get_weight().value() == 10);

		// get_nodes()
		CHECK(edge.get_nodes() == std::make_pair(std::string{"A"}, std::string{"B"}));

		// equality operator
		auto same_edge = W_Edge{"A", "B", 10};
		auto diff_weight = W_Edge{"A", "B", 20};
		auto diff_src = W_Edge{"X", "B", 10};
		auto diff_dst = W_Edge{"A", "Y", 10};

		CHECK(edge == same_edge);
		CHECK_FALSE(edge == diff_weight);
		CHECK_FALSE(edge == diff_src);
		CHECK_FALSE(edge == diff_dst);
	}

	SECTION("UnweightedEdge") {
		auto edge = UW_Edge{"A", "C"};

		// print_edge() formatting
		CHECK(edge.print_edge() == "A -> C | U");

		// get_weight()
		CHECK_FALSE(edge.is_weighted());
		CHECK_FALSE(edge.get_weight().has_value());

		// get_nodes()
		CHECK(edge.get_nodes() == std::make_pair(std::string{"A"}, std::string{"C"}));

		// equality operator
		auto same_edge = UW_Edge{"A", "C"};
		auto diff_src = UW_Edge{"X", "B"};
		auto diff_dst = UW_Edge{"A", "Y"};

		CHECK(edge == same_edge);
		CHECK_FALSE(edge == diff_src);
		CHECK_FALSE(edge == diff_dst);
	}
}

// Helper function to create standard populated graph
auto create_populated_graph() -> gdwg::Graph<std::string, int> {
	auto g = gdwg::Graph<std::string, int>{};
	g.insert_node("A");
	g.insert_node("B");
	g.insert_node("C");
	g.insert_node("D");

	g.insert_edge("A", "B", 5);
	g.insert_edge("A", "B", 2);
	g.insert_edge("A", "C", 10);
	g.insert_edge("A", "A", 1);
	g.insert_edge("B", "C", 15);
	g.insert_edge("A", "B");
	return g;
}

TEST_CASE("Graph Accessors") {
	auto empty_graph = gdwg::Graph<std::string, int>{};
	const auto populated_graph = create_populated_graph();

	SECTION("is_node()") {
		const auto& g = populated_graph;
		CHECK(g.is_node("A"));
		CHECK(g.is_node("B"));
		CHECK(g.is_node("C"));
		CHECK_FALSE(g.is_node("E"));
	}

	SECTION("empty()") {
		CHECK(empty_graph.empty());
		CHECK_FALSE(populated_graph.empty());
	}

	SECTION("is_connected()") {
		const auto& g = populated_graph;

		// Check existing connections
		CHECK(g.is_connected("A", "B"));
		CHECK(g.is_connected("A", "C"));
		CHECK(g.is_connected("B", "C"));
		CHECK(g.is_connected("A", "A")); // Check self loop

		// Check a non-existent connection between existing nodes
		CHECK_FALSE(g.is_connected("A", "D"));
		CHECK_FALSE(g.is_connected("C", "A")); // Check direction
		CHECK_FALSE(g.is_connected("B", "A"));

		// Check throwing if node doesn't exist
		CHECK_THROWS_WITH(g.is_connected("A", "E"),
		                  "Cannot call gdwg::Graph<N, E>::is_connected if src or dst node don't exist in the graph");
		CHECK_THROWS_WITH(g.is_connected("E", "A"),
		                  "Cannot call gdwg::Graph<N, E>::is_connected if src or dst node don't exist in the graph");
	}

	SECTION("nodes()") {
		CHECK(empty_graph.nodes().empty());

		const auto& g = populated_graph;
		auto expected_nodes = std::vector<std::string>{"A", "B", "C", "D"};
		CHECK(g.nodes() == expected_nodes);
	}

	SECTION("edges()") {
		const auto& g = populated_graph;

		auto a_to_b_edges = g.edges("A", "B");
		CHECK(a_to_b_edges.size() == 3);
		// Check for correct order
		CHECK_FALSE(a_to_b_edges[0]->get_weight().has_value());
		CHECK(a_to_b_edges[1]->get_weight().value() == 2);
		CHECK(a_to_b_edges[2]->get_weight().value() == 5);

		auto a_to_c_edges = g.edges("A", "C");
		CHECK(a_to_c_edges.size() == 1);
		CHECK(a_to_c_edges[0]->get_weight().value() == 10);

		// Test a non-existent edge case
		auto a_to_d_edges = g.edges("A", "D");
		CHECK(a_to_d_edges.empty());

		// Check that it throws for non-existent nodes
		CHECK_THROWS_WITH(g.edges("A", "E"),
		                  "Cannot call gdwg::Graph<N, E>::edges if src or dst node don't exist in "
		                  "the graph");
	}

	SECTION("find()") {
		const auto& g = populated_graph;

		// Find an unweighted edge
		auto found_uw = g.find("A", "B");
		CHECK(found_uw != g.end());
		CHECK((*found_uw).from == "A");
		CHECK((*found_uw).to == "B");
		CHECK_FALSE((*found_uw).weight.has_value());

		// Find a weighted edge
		auto found_w = g.find("A", "B", 5);
		CHECK(found_w != g.end());
		CHECK((*found_w).weight.value() == 5);

		// Find a non-existent weighted edge
		auto not_found_w = g.find("A", "B", 999);
		CHECK(not_found_w == g.end());

		// Find a non-existent unweighted edge
		auto not_found_uw = g.find("B", "C");
		CHECK(not_found_uw == g.end());

		// Find an edge from a node with no outgoing edges
		auto not_found_src = g.find("D", "A");
		CHECK(not_found_src == g.end());

		// Find an edge to a non-existent node
		auto not_found_dst = g.find("A", "E");
		CHECK(not_found_dst == g.end());
	}

	SECTION("connections()") {
		const auto& g = populated_graph;

		// Multiple connections
		auto a_connections = g.connections("A");
		auto expected_a_conn = std::vector<std::string>{"A", "B", "C"};
		CHECK(a_connections == expected_a_conn);

		// Single connection
		auto b_connections = g.connections("B");
		auto expected_b_conn = std::vector<std::string>{"C"};
		CHECK(b_connections == expected_b_conn);

		// No outgoing connections
		auto d_connections = g.connections("D");
		CHECK(d_connections.empty());

		// Non-existent node
		CHECK_THROWS_WITH(g.connections("E"),
		                  "Cannot call gdwg::Graph<N, E>::connections if src doesn't exist in the graph");
	}
}

// Helper function to create graph from spec
gdwg::Graph<int, int> create_spec_graph() {
	auto g = gdwg::Graph<int, int>{};

	// Insert all nodes first
	auto nodes = {1, 7, 12, 14, 19, 21, 31, 67};
	for (const auto& n : nodes) {
		g.insert_node(n);
	}

	// Insert all edges
	g.insert_edge(1, 7, 4);
	g.insert_edge(1, 12, 9);
	g.insert_edge(1, 21, 12);
	g.insert_edge(7, 21, 13);
	g.insert_edge(12, 19, 16);
	g.insert_edge(14, 14, 0);
	g.insert_edge(19, 1, 3);
	g.insert_edge(19, 21, 2);
	g.insert_edge(21, 14, 23);
	g.insert_edge(21, 31, 14);

	return g;
}

TEST_CASE("Graph Iterator Access, Comparisons and Extractor") {
	const auto g = create_spec_graph();

	SECTION("begin() and end()") {
		auto empty_graph = gdwg::Graph<int, int>{};
		CHECK(empty_graph.begin() == empty_graph.end());

		// begin() points to first element
		auto it = g.begin();
		CHECK(it != g.end());
		CHECK((*it).from == 1);
		CHECK((*it).to == 7);
		CHECK((*it).weight.value() == 4);

		// Check for number of edges in graph using iterators
		CHECK(std::distance(g.begin(), g.end()) == 10);
	}

	SECTION("operator==") {
		auto g1 = create_spec_graph();
		auto g2 = create_spec_graph();

		CHECK(g1 == g2);

		g2.insert_node(999);
		CHECK_FALSE(g1 == g2);

		auto g3 = create_spec_graph();
		g3.insert_edge(31, 1, 1);
		CHECK_FALSE(g1 == g3);
	}
}

TEST_CASE("Iterator class") {
	using Graph = gdwg::Graph<int, int>;
	using Iterator = Graph::iterator;

	SECTION("Default constructor") {
		auto it1 = Iterator{};
		auto it2 = Iterator{};
		CHECK(it1 == it2);
	}

	auto g = create_spec_graph();

	SECTION("Dereferencing (operator*)") {
		auto it = g.begin();
		const auto& edge_data = *it;

		CHECK(edge_data.from == 1);
		CHECK(edge_data.to == 7);
		CHECK(edge_data.weight.has_value());
		CHECK(edge_data.weight.value() == 4);
	}

	SECTION("Equality and Inequality (operator==)") {
		auto it1 = g.begin();
		auto it2 = g.begin();
		auto it3 = ++g.begin();

		CHECK(it1 == it2);
		CHECK_FALSE(it1 == it3);
		CHECK_FALSE(it1 == g.end());
	}

	SECTION("Pre-increment and Post-increment (operator++)") {
		auto it = g.begin(); // Points to 1->7 | 4

		auto& ref_it = ++it; // Now points to 1->12 | 9

		CHECK(it == ref_it);
		CHECK((*it).from == 1);
		CHECK((*it).to == 12);
		CHECK((*it).weight.value() == 9);

		auto original_it = it++; // it points to 1->21 | 12
		CHECK_FALSE(it == original_it);

		CHECK((*it).from == 1);
		CHECK((*it).to == 21);
		CHECK((*it).weight.value() == 12);

		CHECK((*original_it).from == 1); // Original points to 1->12 | 9
		CHECK((*original_it).to == 12);
		CHECK((*original_it).weight.value() == 9);
	}

	SECTION("Pre-decrement and Post-decrement (operator--)") {
		auto it = g.begin();
		++it; // 1->12 | 9
		++it; // 1->21 | 12

		// Test pre-decrement
		--it; // 1->12 | 9
		CHECK((*it).from == 1);
		CHECK((*it).to == 12);
		CHECK((*it).weight.value() == 9);

		// Test post-decrement
		auto original_it = it--; // 1->7 | 4
		CHECK((*it).from == 1);
		CHECK((*it).to == 7);
		CHECK((*original_it).from == 1); // original should still be 1->12 | 9
		CHECK((*original_it).to == 12);
	}

	SECTION("Iterator traversal at begin() and end()") {
		auto last_it = --g.end(); // 21 -> 31 | 14

		CHECK((*last_it).from == 21);
		CHECK((*last_it).to == 31);
		CHECK((*last_it).weight.value() == 14);

		++last_it;
		CHECK(last_it == g.end());

		auto it = ++g.begin();
		CHECK_FALSE(it == g.begin());
		--it;
		CHECK(it == g.begin());
	}
}

TEST_CASE("Graph Modifiers") {
	using Graph = gdwg::Graph<int, std::string>;

	SECTION("insert_node()") {
		auto g = Graph{};
		CHECK(g.insert_node(10));
		CHECK(g.is_node(10));

		CHECK_FALSE(g.insert_node(10)); // Duplicate node
		CHECK(g.nodes().size() == 1);
	}

	SECTION("insert_edge()") {
		auto g = Graph{10, 20, 30};

		CHECK(g.insert_edge(10, 20, "A"));
		CHECK(g.is_connected(10, 20));

		CHECK(g.insert_edge(10, 20));
		CHECK(g.insert_edge(10, 20, "B"));
		CHECK(g.edges(10, 20).size() == 3);

		CHECK_FALSE(g.insert_edge(10, 20, "A")); // Duplicate edge
		CHECK(g.edges(10, 20).size() == 3);

		// Non-existent src node
		CHECK_THROWS_WITH(g.insert_edge(99, 10, "fail"),
		                  "Cannot call gdwg::Graph<N, E>::insert_edge when either src or dst node does not exist");

		// Non-existent dst node
		CHECK_THROWS_WITH(g.insert_edge(10, 99, "fail"),
		                  "Cannot call gdwg::Graph<N, E>::insert_edge when either src or dst node does not exist");
	}

	SECTION("replace_node()") {
		auto g = Graph{1, 2, 3};
		g.insert_edge(1, 2, "a");
		g.insert_edge(3, 1, "b");

		// Check replacement
		CHECK(g.replace_node(1, 100));
		CHECK_FALSE(g.is_node(1));
		CHECK(g.is_node(100));

		// Edges correctly re-routed
		CHECK(g.is_connected(100, 2));
		CHECK(g.is_connected(3, 100));
		CHECK_THROWS_WITH(g.is_connected(1, 2),
		                  "Cannot call gdwg::Graph<N, E>::is_connected if src or dst node don't exist in the graph");

		// Fail to replace if new_data already exists
		CHECK_FALSE(g.replace_node(2, 100));

		// Check exception for non-existent old_data
		CHECK_THROWS_WITH(g.replace_node(99, 999),
		                  "Cannot call gdwg::Graph<N, E>::replace_node on a node that doesn't exist");
	}

	SECTION("merge_replace_node()") {
		auto g = Graph{1, 2, 3, 4};
		g.insert_edge(1, 2, "w1");
		g.insert_edge(1, 3, "w2");
		g.insert_edge(4, 1, "w3");
		g.insert_edge(2, 3, "w2"); // Duplicate after merge

		g.merge_replace_node(1, 2);

		CHECK_FALSE(g.is_node(1));
		CHECK(g.is_node(2));
		CHECK(g.is_connected(2, 2)); // from original 1->2
		CHECK(g.is_connected(4, 2)); // from original 4->1
		CHECK(g.is_connected(2, 3)); // from original 1->3 and 2->3
		CHECK(g.edges(2, 3).size() == 1); // Duplicate edge was removed

		CHECK_THROWS_WITH(g.merge_replace_node(99, 2),
		                  "Cannot call gdwg::Graph<N, E>::merge_replace_node on old or new data "
		                  "if they don't exist in the graph");
		CHECK_THROWS_WITH(g.merge_replace_node(2, 99),
		                  "Cannot call gdwg::Graph<N, E>::merge_replace_node on old or new data "
		                  "if they don't exist in the graph");
	}

	SECTION("erase_node()") {
		auto g = Graph{1, 2, 3};
		g.insert_edge(1, 2, "w1");
		g.insert_edge(3, 1, "w2");

		CHECK(g.erase_node(1));
		CHECK_FALSE(g.is_node(1));
		CHECK(g.nodes().size() == 2);

		// Check all incoming and outgoing edges are gone
		CHECK_THROWS_AS(g.is_connected(1, 2), std::runtime_error);
		CHECK_THROWS_AS(g.is_connected(3, 1), std::runtime_error);
		CHECK(std::distance(g.begin(), g.end()) == 0);

		// Fail to erase a non-existent node
		CHECK_FALSE(g.erase_node(99));
	}

	SECTION("erase_edge()") {
		auto g = Graph{10, 20, 30};
		g.insert_edge(10, 20, "first");
		g.insert_edge(10, 20, "second");
		g.insert_edge(10, 30, "third");

		CHECK(g.erase_edge(10, 20, "first"));
		CHECK(g.edges(10, 20).size() == 1);
		CHECK(g.find(10, 20, "first") == g.end());
		CHECK_FALSE(g.erase_edge(10, 20, "non-existent")); // Non-existent weight

		// Erase (iterator)
		auto it_to_erase = g.find(10, 30, "third");
		CHECK(it_to_erase != g.end());
		auto next_it = g.erase_edge(it_to_erase);
		CHECK(g.find(10, 30, "third") == g.end());
		CHECK(next_it == g.end());

		// Erase (iterator, iterator)
		// 2 edges "third" and "fourth" between nodes 10 and 30
		g.insert_edge(10, 30, "third");
		g.insert_edge(10, 30, "fourth");
		auto it_start = g.find(10, 30, "fourth");
		auto it_end = g.find(10, 30, "third");
		++it_end; // Point past the element i.e. end()
		auto ret_it = g.erase_edge(it_start, it_end);
		CHECK(g.edges(10, 30).empty());
		CHECK(ret_it == g.end());
	}

	SECTION("clear()") {
		auto g = Graph{1, 2};
		g.insert_edge(1, 2, "w1");
		g.insert_node(11);

		g.clear();
		CHECK(g.empty());
		CHECK(g.nodes().empty());
		CHECK(g.begin() == g.end());
	}
}
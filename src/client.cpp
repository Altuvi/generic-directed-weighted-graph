#include "gdwg_graph.h"

#include <iostream>
#include <string>

auto main() -> int {
	// These are commented out right now
	//  because withour your implementation
	//  it will not compile. Uncomment them
	//  once you've done the work
	auto g = gdwg::Graph<std::string, int>{};
	g.insert_node("hello");
	g.insert_node("how");
	g.insert_node("are");
	g.insert_node("you?");

	g.insert_edge("hello", "how");
	g.insert_edge("hello", "are");
	g.insert_edge("hello", "are", 2);

	g.insert_edge("how", "you?", 1);
	g.insert_edge("how", "hello", 4);

	g.insert_edge("are", "you?", 3);

	std::cout << g << "\n";

	auto num_edges = std::distance(g.begin(), g.end());
	std::cout << "Num edges: " << num_edges << "\n";

	auto g2 = gdwg::Graph<std::string, int>(std::move(g));

	std::cout << "Moved graph:\n" << g2 << "\n";

	// This is a structured binding.
	// https://en.cppreference.com/w/cpp/language/structured_binding
	// It allows you to unpack your tuple.
	for (auto const& [from, to, weight] : g) {
		std::cout << from << " -> " << to << " ";
		if (weight.has_value()) {
			std::cout << "(weight " << weight.value() << ")\n";
		}
		else {
			std::cout << "(no weight)\n";
		}
	}
}

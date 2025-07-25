#ifndef GDWG_GRAPH_H
#define GDWG_GRAPH_H

#include <compare>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>

// TODO: Make both graph and edge generic
//       ... this won't just compile
//       straight away
namespace gdwg {
	template<typename N, typename E>
	class Edge {
	 public:
		virtual ~Edge() = default; // Public destructor

	 private:
		// You may need to add data members and member functions
		template<typename, typename>
		friend class Graph;
	};

	template<typename N, typename E>
	class WeightedEdge : public Edge<N, E> {
	 public:
	 private:
	};

	template<typename N, typename E>
	class UnweightedEdge : public Edge<N, E> {
	 public:
	 private:
	};

	template<typename N, typename E> // N: type of node, E: type of edge
	class Graph {
	 public:
		// Your member functions go here
		// Constructors
		Graph() noexcept = default;

		Graph(std::initializer_list<N> il);

		template<typename InputIt>
		Graph(InputIt first, InputIt last);

		Graph(Graph&& other) noexcept; // move constructor

		auto operator=(Graph&& other) noexcept -> Graph&; // move assignment

		Graph(Graph const& other); // copy constructor

		auto operator=(Graph const& other) -> Graph&; // copy assignment

	 private:
		// Adjacency list of graph
		// {source_node: {destination_node, Edge}}
		std::map<N, std::map<N, std::unique_ptr<Edge<N, E>>>> adjacency_list_;
	};

	// Constructor using initalizer list
	template<typename N, typename E>
	Graph<N, E>::Graph(std::initializer_list<N> il) {
		for (const auto& node : il) {
			adjacency_list_[node]; // Adds node with empty edge map
		}
	}

	// Constructor using iterator
	template<typename N, typename E>
	template<typename InputIt>
	Graph<N, E>::Graph(InputIt first, InputIt last) {
		for (auto it = first; it != last; ++it) {
			adjacency_list_[*it];
		}
	}

	// Move constructor
	template<typename N, typename E>
	Graph<N, E>::Graph(Graph&& other) noexcept
	: adjacency_list_{std::move(other.adjacency_list_)} {}

	// Move assignment
	template<typename N, typename E>
	auto Graph<N, E>::operator=(Graph&& other) noexcept -> Graph& {
		if (this != &other) {
			adjacency_list_ = std::move(other.adjacency_list_);
		}
		return *this;
	}

} // namespace gdwg

#endif // GDWG_GRAPH_H

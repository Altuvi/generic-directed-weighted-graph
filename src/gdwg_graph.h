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
	 private:
		// Adjacency list of graph
		// {source_node: {destination_node, Edge}}
		std::map<N, std::map<N, std::unique_ptr<Edge<N, E>>>> adjacency_list_;
	};
} // namespace gdwg

#endif // GDWG_GRAPH_H

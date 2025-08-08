#ifndef GDWG_GRAPH_H
#define GDWG_GRAPH_H

#include <compare>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>

// TODO: Make both graph and edge generic
//       ... this won't just compile
//       straight away
namespace gdwg {

	// Forward declaration
	template<typename N, typename E>
	class Graph;

	template<typename N, typename E>
	class Edge {
	 public:
		virtual ~Edge() = default; // Public destructor
		virtual auto print_edge() const -> std::string = 0;
		virtual auto is_weighted() const -> bool = 0;
		virtual auto get_weight() const -> std::optional<E> = 0;
		virtual auto get_nodes() const -> std::pair<N, N> = 0;
		virtual auto operator==(Edge const& other) const -> bool = 0;
		virtual auto clone() const -> std::unique_ptr<Edge<N, E>> = 0; // create new unique pointer

	 private:
		// You may need to add data members and member functions
		friend class Graph<N, E>;
	};

	template<typename N, typename E>
	class WeightedEdge : public Edge<N, E> {
	 public:
		WeightedEdge(N const& src, N const& dst, E const& weight)
		: src_{src}
		, dst_{dst}
		, weight_{weight} {}

		auto print_edge() const -> std::string override {
			auto oss = std::ostringstream{};
			oss << src_ << " -> " << dst_ << " | W | " << weight_;
			return oss.str();
		}

		auto is_weighted() const -> bool override {
			return true;
		}

		auto get_weight() const -> std::optional<E> override {
			return weight_;
		}

		auto get_nodes() const -> std::pair<N, N> override {
			return {src_, dst_};
		}

		auto operator==(Edge<N, E> const& other) const -> bool override {
			const auto other_weight = other.get_weight();
			// Return false if other node is unweighted
			if (!other_weight.has_value()) {
				return false;
			}

			const auto other_nodes = other.get_nodes();
			return src_ == other_nodes.first && dst_ == other_nodes.second && weight_ == other_weight.value();
		}

		auto clone() const -> std::unique_ptr<Edge<N, E>> override {
			return std::make_unique<WeightedEdge>(*this);
		}

	 private:
		N src_;
		N dst_;
		E weight_;
	};

	template<typename N, typename E>
	class UnweightedEdge : public Edge<N, E> {
	 public:
		UnweightedEdge(N const& src, N const& dst)
		: src_{src}
		, dst_{dst} {}

		auto print_edge() const -> std::string override {
			auto oss = std::ostringstream{};
			oss << src_ << " -> " << dst_ << " | U";
			return oss.str();
		}

		auto is_weighted() const -> bool override {
			return false;
		}

		auto get_weight() const -> std::optional<E> override {
			return std::nullopt;
		}

		auto get_nodes() const -> std::pair<N, N> override {
			return {src_, dst_};
		}

		auto operator==(Edge<N, E> const& other) const -> bool override {
			const auto other_weight = other.get_weight();
			// Return false if other node is weighted
			if (other_weight.has_value()) {
				return false;
			}

			const auto other_nodes = other.get_nodes();
			return src_ == other_nodes.first && dst_ == other_nodes.second;
		}

		auto clone() const -> std::unique_ptr<Edge<N, E>> override {
			return std::make_unique<UnweightedEdge>(*this);
		}

	 private:
		N src_;
		N dst_;
	};

	template<typename N, typename E>
	struct EdgeComparator {
		// Return true if a should be ordered before b
		auto operator()(const std::unique_ptr<Edge<N, E>>& a, const std::unique_ptr<Edge<N, E>>& b) const -> bool {
			const auto weight_a = a->get_weight();
			const auto weight_b = b->get_weight();

			if (!weight_a.has_value() && weight_b.has_value()) {
				return true;
			}
			if (weight_a.has_value() && !weight_b.has_value()) {
				return false;
			}

			// If both unweighted, return false
			if (!weight_a.has_value() && !weight_b.has_value()) {
				return false;
			}

			// Both weighted at this point
			return *weight_a < *weight_b;
		}
	};

	template<typename N, typename E> // N: type of node, E: type of edge
	class Graph {
	 public:
		class iterator {
		 public:
			using value_type = struct {
				N from;
				N to;
				std::optional<E> weight;
			};
			using reference = value_type;
			using pointer = void;
			using difference_type = std::ptrdiff_t;
			using iterator_category = std::bidirectional_iterator_tag;

			// Iterator constructor
			iterator() = default;

			// Iterator source
			auto operator*() const -> reference {
				return {outer_it_->first, inner_it_->first, (*edge_it_)->get_weight()};
			};

			// Iterator traversal
			auto operator++() -> iterator&;
			auto operator++(int) -> iterator;
			auto operator--() -> iterator&;
			auto operator--(int) -> iterator;

			// Iterator comparison
			auto operator==(iterator const& other) const -> bool {
				return {outer_it_ == other.outer_it_ && inner_it_ == other.inner_it_ && edge_it_ == other.edge_it_};
			}

		 private:
			// Pointer to Graph object
			Graph<N, E> const* parent_graph_;

			// Iterator to outer map pointing to current source node
			// Iterator to inner map pointing to destination node
			// Iterator to edge set pointing to current edge

			using OuterMap =
			    typename std::map<N, std::map<N, std::set<std::unique_ptr<Edge<N, E>>, EdgeComparator<N, E>>>>;
			using InnerMap = typename OuterMap::mapped_type;
			using EdgeSet = typename InnerMap::mapped_type;

			using OuterMapIter = typename OuterMap::const_iterator;
			using InnerMapIter = typename InnerMap::const_iterator;
			using EdgeSetIter = typename EdgeSet::const_iterator;

			OuterMapIter outer_it_;
			InnerMapIter inner_it_;
			EdgeSetIter edge_it_;

			explicit iterator(Graph<N, E> const* parent, OuterMapIter outer, InnerMapIter inner, EdgeSetIter edge)
			: parent_graph_{parent}
			, outer_it_{outer}
			, inner_it_{inner}
			, edge_it_{edge} {}

			friend class Graph<N, E>;
		};

		// Your member functions go here
		// CONSTRUCTORS
		Graph() noexcept = default; // Default constructor
		Graph(std::initializer_list<N> il); // Initializer list constructor
		template<typename InputIt>
		Graph(InputIt first, InputIt last); // Iterator constructor
		Graph(Graph&& other) noexcept; // move constructor
		auto operator=(Graph&& other) noexcept -> Graph&; // move assignment
		Graph(Graph const& other); // copy constructor
		auto operator=(Graph const& other) -> Graph&; // copy assignment

		// MODIFIERS
		auto insert_node(N const& value) -> bool;
		auto insert_edge(N const& src, N const& dst, std::optional<E> weight = std::nullopt) -> bool;
		auto replace_node(N const& old_data, N const& new_data) -> bool;
		auto merge_replace_node(N const& old_data, N const& new_data) -> void;
		auto erase_node(N const& value) -> bool;
		auto erase_edge(N const& src, N const& dst, std::optional<E> weight = std::nullopt) -> bool;
		auto erase_edge(iterator i) -> iterator;
		auto erase_edge(iterator i, iterator s) -> iterator;
		auto clear() noexcept -> void;

		// ACCESSORS
		[[nodiscard]] auto is_node(N const& value) const -> bool {
			return all_nodes_.count(value);
		}

		[[nodiscard]] auto empty() const -> bool {
			return all_nodes_.empty();
		}

		[[nodiscard]] auto is_connected(N const& src, N const& dst) const -> bool;

		[[nodiscard]] auto nodes() const -> std::vector<N> {
			return {all_nodes_.cbegin(), all_nodes_.cend()};
		}

		[[nodiscard]] auto edges(N const& src, N const& dst) const -> std::vector<std::unique_ptr<Edge<N, E>>>;

		[[nodiscard]] auto find(N const& src, N const& dst, std::optional<E> weight = std::nullopt) const -> iterator;

		[[nodiscard]] auto connections(N const& src) const -> std::vector<N>;

		// ITERATOR ACCESS
		[[nodiscard]] auto begin() const -> iterator;
		[[nodiscard]] auto end() const -> iterator;

		// COMPARISONS
		[[nodiscard]] auto operator==(Graph const& other) const -> bool;

		// EXTRACTOR
		friend auto operator<<(std::ostream& os, Graph const& g) -> std::ostream& {
			if (g.empty()) {
				return os;
			}
			for (const auto& node : g.all_nodes_) {
				os << node << " (\n";
				if (g.adjacency_list_.count(node)) {
					const auto& dst_map = g.adjacency_list_.at(node);
					for (const auto& [dst, edge_set] : dst_map) {
						for (const auto& edge_ptr : edge_set) {
							os << "  " << edge_ptr->print_edge() << "\n";
						}
					}
				}
				os << ")\n";
			}
			return os;
		}

	 private:
		// Adjacency list of graph containing only nodes with edges between them
		// {source_node: {destination_node, set(Edges)}} sorted by weight
		using EdgeSet = std::set<std::unique_ptr<Edge<N, E>>, EdgeComparator<N, E>>;
		using NodeMap = std::map<N, EdgeSet>;

		std::set<N> all_nodes_;
		std::map<N, NodeMap> adjacency_list_;
	};

	// Constructor using iterator
	template<typename N, typename E>
	template<typename InputIt>
	Graph<N, E>::Graph(InputIt first, InputIt last) {
		for (auto it = first; it != last; ++it) {
			all_nodes_.insert(*it);
		}
	}

	// Constructor using initalizer list
	template<typename N, typename E>
	Graph<N, E>::Graph(std::initializer_list<N> il)
	: Graph(il.begin(), il.end()) {}

	// Move constructor
	template<typename N, typename E>
	Graph<N, E>::Graph(Graph&& other) noexcept
	: all_nodes_{std::move(other.all_nodes_)}
	, adjacency_list_{std::move(other.adjacency_list_)} {}

	// Move assignment
	template<typename N, typename E>
	auto Graph<N, E>::operator=(Graph&& other) noexcept -> Graph& {
		if (this != &other) {
			all_nodes_ = std::move(other.all_nodes_);
			adjacency_list_ = std::move(other.adjacency_list_);
		}
		return *this;
	}

	// Copy constructor: TODO
	template<typename N, typename E>
	Graph<N, E>::Graph(Graph const& other)
	: all_nodes_{other.all_nodes_} {
		for (const auto& [src_node, dst_map] : other.adjacency_list_) {
			for (const auto& [dst_node, edge_set] : dst_map) {
				for (const auto& edge_ptr : edge_set) {
					adjacency_list_[src_node][dst_node].insert(edge_ptr->clone());
				}
			}
		}
	}

	// Copy assignment
	template<typename N, typename E>
	auto Graph<N, E>::operator=(Graph const& other) -> Graph& {
		if (this != &other) {
			Graph temp{other};
			std::swap(all_nodes_, temp.all_nodes_);
			std::swap(adjacency_list_, temp.adjacency_list_);
		}
		return *this;
	}

	// MODIFIERS:
	template<typename N, typename E>
	auto Graph<N, E>::insert_node(N const& value) -> bool {
		if (all_nodes_.count(value)) {
			return false;
		}
		// Node doesn't exist so default create one
		all_nodes_.insert(value);
		return true;
	}

	template<typename N, typename E>
	auto Graph<N, E>::insert_edge(N const& src, N const& dst, std::optional<E> weight) -> bool {
		if (!is_node(src) || !is_node(dst)) {
			throw std::runtime_error("Cannot call gdwg::Graph<N, E>::insert_edge when either src or dst node does "
			                         "not exist");
		}

		auto new_edge = std::unique_ptr<Edge<N, E>>{};
		if (weight.has_value()) {
			new_edge = std::make_unique<WeightedEdge<N, E>>(src, dst, *weight);
		}
		else {
			new_edge = std::make_unique<UnweightedEdge<N, E>>(src, dst);
		}

		// insert() returns pair of iterator to inserted element and bool if insertion took place
		const auto [iter, was_inserted] = adjacency_list_[src][dst].insert(std::move(new_edge));

		return was_inserted;
	}

	template<typename N, typename E>
	auto Graph<N, E>::replace_node(N const& old_data, N const& new_data) -> bool {
		if (!is_node(old_data)) {
			throw std::runtime_error("Cannot call gdwg::Graph<N, E>::replace_node on a node that doesn't exist");
		}

		// Check new data already exists
		if (is_node(new_data)) {
			return false;
		}

		this->all_nodes_.erase(old_data);
		this->all_nodes_.insert(new_data);

		// Create snapshot of adjacency list
		auto edges_to_rebuild = std::vector<std::tuple<N, N, std::optional<E>>>{};
		for (const auto& edge_data : *this) {
			edges_to_rebuild.emplace_back(edge_data.from, edge_data.to, edge_data.weight);
		}

		// Update edge data in snapshot vector
		for (auto& [from, to, weight] : edges_to_rebuild) {
			if (from == old_data) {
				from = new_data;
			}
			if (to == old_data) {
				to = new_data;
			}
		}

		// Clear old adjacency list
		this->adjacency_list_.clear();

		// Rebuild new adjacency list
		for (const auto& [from, to, weight] : edges_to_rebuild) {
			this->insert_edge(from, to, weight);
		}
		return true;
	}

	template<typename N, typename E>
	auto Graph<N, E>::merge_replace_node(N const& old_data, N const& new_data) -> void {
		if (!is_node(old_data) || !is_node(new_data)) {
			throw std::runtime_error("Cannot call gdwg::Graph<N, E>::merge_replace_node on old or new data if they "
			                         "don't exist in the graph");
		}

		if (old_data == new_data) {
			return;
		}

		this->all_nodes_.erase(old_data);

		// Create snapshot of adjacency list
		auto edges_to_rebuild = std::vector<std::tuple<N, N, std::optional<E>>>{};
		for (const auto& edge_data : *this) {
			edges_to_rebuild.emplace_back(edge_data.from, edge_data.to, edge_data.weight);
		}

		// Update edge data in snapshot vector
		for (auto& [from, to, weight] : edges_to_rebuild) {
			if (from == old_data) {
				from = new_data;
			}
			if (to == old_data) {
				to = new_data;
			}
		}

		// Clear old adjacency list
		this->adjacency_list_.clear();

		// Rebuild new adjacency list
		for (const auto& [from, to, weight] : edges_to_rebuild) {
			// Already handles duplicates due to set data structure
			this->insert_edge(from, to, weight);
		}
	}

	template<typename N, typename E>
	auto Graph<N, E>::erase_node(N const& value) -> bool {
		if (!is_node(value)) {
			return false;
		}

		all_nodes_.erase(value);
		// Check if node has edges
		// Erase if source node
		adjacency_list_.erase(value);

		// Erase if dest node
		for (auto outer_it = adjacency_list_.begin(); outer_it != adjacency_list_.end();) {
			auto& dst_map = outer_it->second;
			dst_map.erase(value);

			// Cleanup if map becomes empty
			if (dst_map.empty()) {
				outer_it = adjacency_list_.erase(outer_it);
			}
			else {
				++outer_it;
			}
		}
		return true;
	}

	template<typename N, typename E>
	auto Graph<N, E>::erase_edge(N const& src, N const& dst, std::optional<E> weight) -> bool {
		if (!is_node(src) || !is_node(dst)) {
			throw std::runtime_error("Cannot call gdwg::Graph<N, E>::erase_edge on src or dst if they don't exist in "
			                         "the graph");
		}

		auto src_it = adjacency_list_.find(src);
		if (src_it == adjacency_list_.end()) {
			return false;
		}

		auto& dst_map = src_it->second;
		auto dst_it = dst_map.find(dst);
		if (dst_it == dst_map.end()) {
			return false;
		}

		auto& edge_set = dst_it->second;
		auto edge_to_erase_it = edge_set.end(); // Default to not found

		// Find specified edge
		for (auto it = edge_set.begin(); it != edge_set.end(); ++it) {
			if ((*it)->get_weight() == weight) {
				edge_to_erase_it = it;
				break;
			}
		}

		// Edge not found
		if (edge_to_erase_it == edge_set.end()) {
			return false;
		}

		// Edge found
		edge_set.erase(edge_to_erase_it);

		// Clean up if edge set becomes empty
		if (edge_set.empty()) {
			dst_map.erase(dst_it);
		}
		// Clean up if dst map becomes empty
		if (dst_map.empty()) {
			adjacency_list_.erase(src_it);
		}

		return true;
	}

	template<typename N, typename E>
	auto Graph<N, E>::erase_edge(iterator i) -> iterator {
		// Check iterator points to valid edge
		if (i == this->end()) {
			return this->end();
		}

		const auto edge_data = *i; // get edge data
		// Create copy of i and increment it
		auto next_it = i;
		++next_it;

		this->erase_edge(edge_data.from, edge_data.to, edge_data.weight);
		return next_it;
	}

	template<typename N, typename E>
	auto Graph<N, E>::erase_edge(iterator i, iterator s) -> iterator {
		// Create temp vector to store data of edges to be erased
		auto edges_to_erase = std::vector<typename iterator::value_type>{};

		// Loop through range and push data to vector
		for (auto it = i; it != s; ++it) {
			edges_to_erase.push_back(*it);
		}

		// Loop through vector and call erase edge function
		for (const auto& edge_data : edges_to_erase) {
			this->erase_edge(edge_data.from, edge_data.to, edge_data.weight);
		}
		return s;
	}

	template<typename N, typename E>
	auto Graph<N, E>::clear() noexcept -> void {
		all_nodes_.clear();
		adjacency_list_.clear();
	}

	// ACCESSORS:
	template<typename N, typename E>
	auto Graph<N, E>::is_connected(N const& src, N const& dst) const -> bool {
		if (!is_node(src) || !is_node(dst)) {
			throw std::runtime_error("Cannot call gdwg::Graph<N, E>::is_connected if src or dst node don't exist "
			                         "in the graph");
		}

		// Find source node
		const auto src_it = adjacency_list_.find(src);

		// Check if source node has outgoing edges
		if (src_it == adjacency_list_.end()) {
			return false;
		}

		// Find destination node
		const auto& dst_map = src_it->second;
		const auto dst_it = dst_map.find(dst);

		// Source exists but no edges to destination
		if (dst_it == dst_map.end())
			return false;

		// Is connected if edge set is not empty
		const auto& edge_set = dst_it->second;
		return !edge_set.empty();
	}

	template<typename N, typename E>
	auto Graph<N, E>::edges(N const& src, N const& dst) const -> std::vector<std::unique_ptr<Edge<N, E>>> {
		if (!is_node(src) || !is_node(dst)) {
			throw std::runtime_error("Cannot call gdwg::Graph<N, E>::edges if src or dst node don't exist in the "
			                         "graph");
		}
		auto edges_vec = std::vector<std::unique_ptr<Edge<N, E>>>{};

		// Find source node
		const auto src_it = adjacency_list_.find(src);

		// If no outgoing edges from src node, return empty vector
		if (src_it == adjacency_list_.end()) {
			return edges_vec;
		}

		// Find destination node
		const auto& dst_map = src_it->second;
		const auto dst_it = dst_map.find(dst);

		// If no edges between src and dst nodes, return empty vector
		if (dst_it == dst_map.end()) {
			return edges_vec;
		}

		const auto& edge_set = dst_it->second;
		for (const auto& edge_ptr : edge_set) {
			edges_vec.push_back(edge_ptr->clone());
		}
		return edges_vec;
	}

	template<typename N, typename E>
	auto Graph<N, E>::find(N const& src, N const& dst, std::optional<E> weight) const -> iterator {
		const auto src_it = adjacency_list_.find(src);
		if (src_it == adjacency_list_.end()) {
			return this->end();
		}

		const auto& dst_map = src_it->second;
		const auto dst_it = dst_map.find(dst);
		if (dst_it == dst_map.end()) {
			return this->end();
		}

		const auto& edge_set = dst_it->second;
		if (!weight.has_value()) {
			if (edge_set.empty()) {
				return this->end();
			}
			// Check if first edge of edge set is unweighted
			const auto edge_it = edge_set.cbegin();
			if (!(*edge_it)->get_weight().has_value()) {
				return iterator(this, src_it, dst_it, edge_it);
			}
			else {
				return this->end();
			}
		}
		else {
			// Create temp edge object to find edge in set
			auto derived_probe = std::make_unique<WeightedEdge<N, E>>(src, dst, *weight);
			auto base_probe = std::unique_ptr<Edge<N, E>>{std::move(derived_probe)};
			const auto edge_it = edge_set.find(base_probe);

			if (edge_it != edge_set.end()) {
				return iterator(this, src_it, dst_it, edge_it);
			}
			return this->end();
		}
	}

	template<typename N, typename E>
	auto Graph<N, E>::connections(N const& src) const -> std::vector<N> {
		if (!is_node(src)) {
			throw std::runtime_error("Cannot call gdwg::Graph<N, E>::connections if src doesn't exist in the graph");
		}

		auto nodes_vec = std::vector<N>{};
		const auto src_it = adjacency_list_.find(src);

		if (src_it == adjacency_list_.end()) {
			return nodes_vec;
		}

		const auto& dst_map = src_it->second;
		for (const auto& pair : dst_map) {
			nodes_vec.push_back(pair.first);
		}
		return nodes_vec;
	}

	// ITERATOR ACCESS
	template<typename N, typename E>
	auto Graph<N, E>::begin() const -> iterator {
		if (adjacency_list_.empty()) {
			return this->end();
		}

		auto outer_it = adjacency_list_.cbegin();
		auto inner_it = outer_it->second.cbegin();
		auto edge_it = inner_it->second.cbegin();
		return iterator(this, outer_it, inner_it, edge_it);
	}

	template<typename N, typename E>
	auto Graph<N, E>::end() const -> iterator {
		auto outer_it = adjacency_list_.cend();
		return iterator(this, outer_it, {}, {});
	}

	// COMPARISONS
	template<typename N, typename E>
	auto Graph<N, E>::operator==(Graph const& other) const -> bool {
		if (this->all_nodes_ != other.all_nodes_) {
			return false;
		}

		if (this->adjacency_list_.size() != other.adjacency_list_.size()) {
			return false;
		}

		// Perform deep comparison of adjacency lists
		auto this_src_it = this->adjacency_list_.cbegin();
		auto other_src_it = other.adjacency_list_.cbegin();

		while (this_src_it != this->adjacency_list_.cend()) {
			// Compare source nodes
			if (this_src_it->first != other_src_it->first) {
				return false;
			}

			const auto& this_dst_map = this_src_it->second;
			const auto& other_dst_map = other_src_it->second;
			if (this_dst_map.size() != other_dst_map.size()) {
				return false;
			}

			auto this_dst_it = this_dst_map.cbegin();
			auto other_dst_it = other_dst_map.cbegin();

			while (this_dst_it != this_dst_map.cend()) {
				// Compare dest nodes
				if (this_dst_it->first != other_dst_it->first) {
					return false;
				}

				// Compare edge sets
				const auto& this_edge_set = this_dst_it->second;
				const auto& other_edge_set = other_dst_it->second;

				if (this_edge_set.size() != other_edge_set.size()) {
					return false;
				}

				bool const sets_are_equal = std::equal(this_edge_set.cbegin(),
				                                       this_edge_set.cend(),
				                                       other_edge_set.cbegin(),
				                                       [](const auto& this_edge_ptr, const auto& other_edge_ptr) {
					                                       return *this_edge_ptr == *other_edge_ptr;
				                                       });

				if (!sets_are_equal) {
					return false;
				}
				// Increment this and other dest nodes
				++this_dst_it;
				++other_dst_it;
			}
			// Increment this and other source nodes
			++this_src_it;
			++other_src_it;
		}
		return true;
	}

	// ITERATORS
	template<typename N, typename E>
	auto Graph<N, E>::iterator::operator++() -> iterator& {
		++edge_it_;
		// If not reach end of edge set return
		if (edge_it_ != inner_it_->second.cend())
			return *this;

		// End of edge set reached, increment dst iter
		++inner_it_;
		if (inner_it_ != outer_it_->second.cend()) {
			edge_it_ = inner_it_->second.cbegin();
			return *this;
		}

		// End of dst keys reached, increment src iter
		++outer_it_;
		if (outer_it_ != parent_graph_->adjacency_list_.cend()) {
			inner_it_ = outer_it_->second.cbegin();
			edge_it_ = inner_it_->second.cbegin();
			return *this;
		}

		inner_it_ = {};
		edge_it_ = {};
		return *this; // end()
	}

	template<typename N, typename E>
	auto Graph<N, E>::iterator::operator++(int) -> iterator {
		auto temp = *this;
		++*this;
		return temp;
	}

	template<typename N, typename E>
	auto Graph<N, E>::iterator::operator--() -> iterator& {
		// Decrementing end() iter
		if (outer_it_ == parent_graph_->adjacency_list_.cend()) {
			outer_it_ = std::prev(parent_graph_->adjacency_list_.cend());
			inner_it_ = std::prev(outer_it_->second.cend());
			edge_it_ = std::prev(inner_it_->second.cend());
			return *this;
		}

		// If iter not at start of edge set
		if (edge_it_ != inner_it_->second.cbegin()) {
			--edge_it_;
			return *this;
		}

		// Iter now at start of edge set
		// Point to previous dst node and last edge
		if (inner_it_ != outer_it_->second.cbegin()) {
			--inner_it_;
			edge_it_ = std::prev(inner_it_->second.cend());
			return *this;
		}

		// Inner iter now at start of dest map
		// Point to previous src node, thus last dest node and last edge
		if (outer_it_ != parent_graph_->adjacency_list_.cbegin()) {
			--outer_it_;
			inner_it_ = std::prev(outer_it_->second.cend());
			edge_it_ = std::prev(inner_it_->second.cend());
			return *this;
		}

		// Should point to start of graph if reached here
		// Decrementing would be undefined behaviour
		return *this;
	}

	template<typename N, typename E>
	auto Graph<N, E>::iterator::operator--(int) -> iterator {
		auto temp = *this;
		--*this;
		return temp;
	}
} // namespace gdwg

#endif // GDWG_GRAPH_H

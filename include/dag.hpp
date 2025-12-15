#pragma once

#include "dag_node.hpp"

#include <unordered_set>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <stdint.h>
#include <iterator>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <cstddef>
#include <utility>

#include "loguru.hpp"

namespace dag {

namespace detail {
enum class NodeVisitType;
}

template<typename ValueType>
class Dag {
  public:
    Dag();

    void
    SetNode( size_t index, DagNode<ValueType> node );
    size_t
    AddNode( DagNode<ValueType> node );

    const DagNode<ValueType>*
    GetNode( size_t index ) const;
    DagNode<ValueType>*
    GetNode( size_t index );

    void
    ComputePreds();

    ssize_t
    AddStart();
    size_t
    AddEnd();

    std::vector<size_t>
    TopSort();

    void
    Rebuild( const std::vector<size_t> new_order );

    bool
    IsAcyclic( size_t start_idx ) const;

    Dag
    CreateDominatorTree( size_t start_idx );
    Dag
    CreatePostDominatorTree( size_t end_idx );

  private:
    std::vector<std::vector<size_t>>
    EvaluateDominatorTable( size_t start_idx, const std::vector<size_t>& all_nodes ) const;

    std::vector<size_t>
    EvaluateImmediateDominators( size_t                                  start_idx,
                                 const std::vector<size_t>&              all_nodes,
                                 const std::vector<std::vector<size_t>>& dominator_table ) const;

    Dag
    BuildDominatorTree( size_t                     start_idx,
                        const std::vector<size_t>& all_nodes,
                        const std::vector<size_t>& idominators ) const;

    std::vector<std::vector<size_t>>
    EvaluatePostDominatorTable( size_t end_idx, const std::vector<size_t>& all_nodes ) const;

    std::vector<size_t>
    EvaluateImmediatePostDominators( size_t                                  end_idx,
                                     const std::vector<size_t>&              all_nodes,
                                     const std::vector<std::vector<size_t>>& post_dominator_table ) const;

    Dag
    BuildPostDominatorTree( size_t                     end_idx,
                            const std::vector<size_t>& all_nodes,
                            const std::vector<size_t>& ipost_dominators ) const;

    using OptionalNode = std::optional<DagNode<ValueType>>;
    std::vector<OptionalNode> nodes_;

    size_t
    FindFreeIndex();

    void
    IsAcyclicRecursive( size_t start_idx, bool* has_cycle, std::vector<detail::NodeVisitType>& nodes_visit_type ) const;

    void
    TopSortRecursive( size_t                              node_idx,
                      std::vector<detail::NodeVisitType>& nodes_visit_type,
                      std::vector<size_t>&                sorted_nodes_indices );

    static constexpr size_t kNodesMinSize_ = 16ull;
};

// ========================| Implementation |========================

namespace detail {

constexpr float kGrowthFactor = 2.0f;

inline constexpr size_t
GetResizeSize( size_t index ) noexcept
{
    return static_cast<size_t>( static_cast<float>( index ) * kGrowthFactor );
}

} // namespace detail

template<typename ValueType>
Dag<ValueType>::Dag() : nodes_( kNodesMinSize_ )
{
}

template<typename ValueType>
void
Dag<ValueType>::SetNode( size_t index, DagNode<ValueType> node )
{
    if ( index >= nodes_.size() )
    {
        nodes_.resize( detail::GetResizeSize( index + 1 ) );
    }

    nodes_[index] = std::move( node );
}

template<typename ValueType>
size_t
Dag<ValueType>::AddNode( DagNode<ValueType> node )
{
    size_t free_index = FindFreeIndex();

    nodes_[free_index] = std::move( node );
    return free_index;
}

template<typename ValueType>
size_t
Dag<ValueType>::FindFreeIndex()
{
    const auto nodes_size = nodes_.size();

    size_t node_idx = 0;
    for ( node_idx = 0; node_idx < nodes_size; node_idx++ )
    {
        if ( !nodes_[node_idx].has_value() )
            return node_idx;
    }

    nodes_.resize( detail::GetResizeSize( node_idx + 1 ) );
    return node_idx;
}

template<typename ValueType>
const DagNode<ValueType>*
Dag<ValueType>::GetNode( size_t index ) const
{
    const OptionalNode& node = nodes_.at( index );
    if ( node.has_value() )
    {
        return &node.value();
    }
    return nullptr;
}

template<typename ValueType>
DagNode<ValueType>*
Dag<ValueType>::GetNode( size_t index )
{
    OptionalNode& node = nodes_.at( index );
    if ( node.has_value() )
    {
        return &node.value();
    }
    return nullptr;
}

template<typename ValueType>
void
Dag<ValueType>::ComputePreds()
{
    const size_t initial_nodes_size = nodes_.size();

    for ( size_t node_idx = 0; node_idx < initial_nodes_size; node_idx++ )
    {
        if ( nodes_[node_idx].has_value() )
        {
            nodes_[node_idx].value().ClearPreds();
        }
    }

    for ( size_t pred_idx = 0; pred_idx < initial_nodes_size; pred_idx++ )
    {
        if ( !nodes_[pred_idx].has_value() )
        {
            continue;
        }

        const auto& succs = nodes_[pred_idx].value().GetSuccs();
        for ( size_t succ_idx : succs )
        {
            if ( succ_idx >= nodes_.size() )
            {
                nodes_.resize( detail::GetResizeSize( succ_idx + 1 ) );
            }

            if ( !nodes_[succ_idx].has_value() )
            {
                nodes_[succ_idx] = DagNode<ValueType>{};
            }

            nodes_[succ_idx].value().PredAdd( pred_idx );
        }
    }

    const size_t final_nodes_size = nodes_.size();
    for ( size_t node_idx = 0; node_idx < final_nodes_size; node_idx++ )
    {
        if ( !nodes_[node_idx].has_value() )
        {
            continue;
        }

        auto& preds = nodes_[node_idx].value().GetPreds();
        std::sort( preds.begin(), preds.end() );
        preds.erase( std::unique( preds.begin(), preds.end() ), preds.end() );
    }
}

// ========================| Add Start/End |========================

template<typename ValueType>
ssize_t
Dag<ValueType>::AddStart()
{
    std::vector<int> node_is_root( nodes_.size(), 1 );

    const auto nodes_size = nodes_.size();
    // For all nodes, ...
    for ( size_t node_idx = 0; node_idx < nodes_size; node_idx++ )
    {
        if ( !nodes_[node_idx].has_value() )
        {
            DLOG_F( INFO, "Does not have value: %zu", node_idx );
            node_is_root[node_idx] = 0;
            continue;
        }

        const auto&  node            = nodes_[node_idx].value();
        const auto&  node_succs      = node.GetSuccs();
        const size_t node_succs_size = node_succs.size();
        DLOG_F( INFO, "Node %zu with %zu succ", node_idx, node_succs_size );

        // For all their succs, ...
        for ( size_t succ_idx = 0; succ_idx < node_succs_size; succ_idx++ )
        {
            size_t succ = node_succs[succ_idx];
            DLOG_F( INFO, "Node %zu has succ %zu, removing...", node_idx, succ );
            // Remove from this vector
            node_is_root[succ] = 0;
        }
    }

    DagNode<ValueType> dag_node{};
    size_t             node_has_preds_size = node_is_root.size();
    for ( size_t i = 0; i < node_has_preds_size; i++ )
    {
        if ( node_is_root[i] )
        {
            dag_node.SuccAdd( i );
            DLOG_F( INFO, "Found root %zu", i );
        }
    }

    if ( dag_node.GetSuccs().size() == 0 )
    {
        // Graph is cyclic
        return -1;
    }

    if ( dag_node.GetSuccs().size() == 1 )
    {
        // If only 1 root, no need to create extra nodes
        return static_cast<ssize_t>( dag_node.GetSuccs()[0] );
    }

    DLOG_F( INFO, "Found %zu roots", dag_node.GetSuccs().size() );

    size_t start_index = AddNode( std::move( dag_node ) );
    return static_cast<ssize_t>( start_index );
}

template<typename ValueType>
size_t
Dag<ValueType>::AddEnd()
{
    std::vector<int> node_is_leaf( nodes_.size(), 0 );

    size_t n_leaves = 0;

    const auto nodes_size = nodes_.size();
    for ( size_t node_idx = 0; node_idx < nodes_size; node_idx++ )
    {
        if ( !nodes_[node_idx].has_value() )
        {
            continue;
        }

        const auto&  node            = nodes_[node_idx].value();
        const auto&  node_succs      = node.GetSuccs();
        const size_t node_succs_size = node_succs.size();

        if ( node_succs_size == 0 )
        {
            n_leaves++;
            node_is_leaf[node_idx] = 1;
        }
    }

    // If end already exists
    if ( n_leaves == 1 )
    {
        for ( size_t node_idx = 0; node_idx < nodes_size; node_idx++ )
        {
            if ( node_is_leaf[node_idx] )
                return node_idx;
        }
    }

    size_t node_is_leaf_size = node_is_leaf.size();

    DagNode<ValueType> dag_node{};
    size_t             end_index = AddNode( std::move( dag_node ) );
    for ( size_t i = 0; i < node_is_leaf_size; i++ )
    {
        if ( node_is_leaf[i] )
        {
            nodes_[i].value().SuccAdd( end_index );
        }
    }

    return end_index;
}

// ========================| IsAcyclic |========================

namespace detail {

enum class NodeVisitType {
    Unvisited,
    Visiting,
    Visited,
};

} // namespace detail

template<typename ValueType>
void
Dag<ValueType>::IsAcyclicRecursive( size_t                              start_idx,
                                    bool*                               has_cycle,
                                    std::vector<detail::NodeVisitType>& nodes_visit_type ) const
{
    const auto& node = nodes_.at( start_idx );
    if ( !node.has_value() )
        return;

    const auto&  node_succs      = node.value().GetSuccs();
    const size_t node_succs_size = node_succs.size();

    nodes_visit_type[start_idx] = detail::NodeVisitType::Visiting;
    for ( size_t i = 0; i < node_succs_size; i++ )
    {
        size_t succ = node_succs[i];

        switch ( nodes_visit_type[succ] )
        {
            case detail::NodeVisitType::Unvisited:
                IsAcyclicRecursive( succ, has_cycle, nodes_visit_type );
                nodes_visit_type[succ] = detail::NodeVisitType::Visited;
                break;

            case detail::NodeVisitType::Visiting:
                *has_cycle = true;
                return;

            case detail::NodeVisitType::Visited:
                break;

            default:
                assert( 0 );
                return;
        }
    }
}

template<typename ValueType>
bool
Dag<ValueType>::IsAcyclic( size_t start_idx ) const
{
    std::vector<detail::NodeVisitType> nodes_visit_type( nodes_.size(), detail::NodeVisitType::Unvisited );

    bool has_cycle = false;
    IsAcyclicRecursive( start_idx, &has_cycle, nodes_visit_type );
    return !has_cycle;
}

// ========================| TopSort |========================

template<typename ValueType>
void
Dag<ValueType>::TopSortRecursive( size_t                              node_idx,
                                  std::vector<detail::NodeVisitType>& nodes_visit_type,
                                  std::vector<size_t>&                sorted_nodes_indices )
{
    if ( nodes_visit_type[node_idx] == detail::NodeVisitType::Visited )
        return;

    if ( nodes_visit_type[node_idx] == detail::NodeVisitType::Visiting )
        throw std::runtime_error( "Topsorting graph with a cycle" );

    nodes_visit_type[node_idx] = detail::NodeVisitType::Visiting;

    auto& succs = nodes_[node_idx].value().GetSuccs();
    for ( size_t succ : succs )
    {
        TopSortRecursive( succ, nodes_visit_type, sorted_nodes_indices );
    }

    nodes_visit_type[node_idx] = detail::NodeVisitType::Visited;
    sorted_nodes_indices.push_back( node_idx );
}

template<typename ValueType>
std::vector<size_t>
Dag<ValueType>::TopSort()
{
    const size_t nodes_size = nodes_.size();

    std::vector<detail::NodeVisitType> nodes_visit_type( nodes_size, detail::NodeVisitType::Unvisited );
    std::vector<size_t>                sorted_nodes_indices;
    sorted_nodes_indices.reserve( nodes_size );

    for ( size_t node_idx = 0; node_idx < nodes_size; node_idx++ )
    {
        if ( !nodes_[node_idx].has_value() )
            continue;

        if ( nodes_visit_type[node_idx] != detail::NodeVisitType::Unvisited )
            continue;

        TopSortRecursive( node_idx, nodes_visit_type, sorted_nodes_indices );
    }
    return sorted_nodes_indices;
}

template<typename ValueType>
void
Dag<ValueType>::Rebuild( const std::vector<size_t> new_order )
{
    const std::vector<size_t>& new_to_old = new_order;

    const size_t old_storage_size = nodes_.size();

    size_t used_count = 0;
    for ( const auto& opt : nodes_ )
    {
        if ( opt.has_value() )
            used_count++;
    }

    if ( new_to_old.size() != used_count )
    {
        throw std::invalid_argument( "Rebuild: new_order must contain all exitsing nodes" );
    }

    const size_t        kInvalid = SIZE_MAX;
    std::vector<size_t> old_to_new( old_storage_size, kInvalid );

    for ( size_t new_idx = 0; new_idx < new_to_old.size(); new_idx++ )
    {
        const size_t old_idx = new_to_old[new_idx];

        // TODO: add checks for new_order correctness

        old_to_new[old_idx] = new_idx;
    }

    const size_t              new_storage_size = std::max( kNodesMinSize_, new_to_old.size() );
    std::vector<OptionalNode> rebuilt( new_storage_size );

    for ( size_t new_idx = 0; new_idx < new_to_old.size(); new_idx++ )
    {
        const size_t old_idx = new_to_old[new_idx];

        DagNode<ValueType> node = std::move( nodes_[old_idx].value() );

        std::vector<size_t> remapped_succs;
        remapped_succs.reserve( node.GetSuccs().size() );

        for ( size_t old_succ : node.GetSuccs() )
        {
            remapped_succs.push_back( old_to_new[old_succ] );
        }

        node.SetSuccs( std::move( remapped_succs ) );
        node.ClearPreds();
        rebuilt[new_idx] = std::move( node );
    }

    nodes_.swap( rebuilt );
    ComputePreds();
}

// ========================| (Post)Dominators |========================

namespace detail {

std::vector<size_t>
VectorUnion( const std::vector<size_t>& a, const std::vector<size_t>& b )
{

    std::unordered_set<size_t> set;
    set.reserve( a.size() + b.size() );

    for ( size_t x : a )
        set.insert( x );

    for ( size_t x : b )
        set.insert( x );

    return std::vector<size_t>( set.begin(), set.end() );
}

std::vector<size_t>
VectorIntersection( const std::vector<size_t>& a, const std::vector<size_t>& b )
{

    std::unordered_set<size_t> set( a.begin(), a.end() );
    std::vector<size_t>        result;
    result.reserve( std::min( a.size(), b.size() ) );

    for ( size_t x : b )
        if ( set.erase( x ) )
            result.push_back( x );

    return result;
}

std::vector<size_t>
IntersectionOfPredDominators( const std::vector<size_t>&              preds,
                              const std::vector<std::vector<size_t>>& dominator_table )
{
    if ( preds.empty() )
        return {};

    std::vector<size_t> result;
    bool                first = true;

    for ( size_t p : preds )
    {
        if ( p >= dominator_table.size() )
            throw std::runtime_error( "suka123" );

        std::vector<size_t> row = dominator_table[p];
        std::sort( row.begin(), row.end() );
        row.erase( std::unique( row.begin(), row.end() ), row.end() );

        if ( first )
        {
            result = std::move( row );
            first  = false;
        } else
        {
            std::vector<size_t> tmp;
            tmp.reserve( std::min( result.size(), row.size() ) );

            std::set_intersection( result.begin(), result.end(), row.begin(), row.end(), std::back_inserter( tmp ) );

            result = std::move( tmp );

            if ( result.empty() )
                break;
        }
    }

    return result;
}

bool
HaveSameElements( const std::vector<size_t>& a, const std::vector<size_t>& b )
{
    if ( a.size() != b.size() )
        return false;

    std::unordered_set<size_t> s( a.begin(), a.end() );

    for ( size_t x : b )
        if ( !s.contains( x ) )
            return false;

    return true;
}

void
DumpDominatorTable( const std::vector<std::vector<size_t>> dominator_table )
{
    for ( size_t i = 0; i < dominator_table.size(); i++ )
    {
        std::ostringstream line;
        line << "  [" << i << "] { ";

        for ( size_t j = 0; j < dominator_table[i].size(); ++j )
        {
            line << dominator_table[i][j];
            if ( j + 1 < dominator_table[i].size() )
                line << ", ";
        }

        line << " }";
        DLOG_F( INFO, "%s", line.str().c_str() );
    }
}

void
DumpVector( const std::vector<size_t>& vec )
{
    std::ostringstream line;

    for ( size_t i = 0; i < vec.size(); i++ )
    {
        line << "[" << i << "] = " << vec[i];
        if ( i + 1 < vec.size() )
            line << ", ";
    }

    line << " }";
    DLOG_F( INFO, "%s", line.str().c_str() );
}

} // namespace detail

template<typename ValueType>
Dag<ValueType>
Dag<ValueType>::CreateDominatorTree( size_t start_idx )
{
    ComputePreds();

    const size_t n_nodes = nodes_.size();

    std::vector<size_t> all_nodes;
    for ( size_t i = 0; i < n_nodes; i++ )
    {
        if ( nodes_[i].has_value() )
            all_nodes.push_back( i );
    }

    auto dominator_table = EvaluateDominatorTable( start_idx, all_nodes );
    auto idominators     = EvaluateImmediateDominators( start_idx, all_nodes, dominator_table );

    return BuildDominatorTree( start_idx, all_nodes, idominators );
}

// FIXME: should have a common implementation with dominator tree without copypaste
template<typename ValueType>
Dag<ValueType>
Dag<ValueType>::CreatePostDominatorTree( size_t end_idx )
{
    const size_t n_nodes = nodes_.size();

    std::vector<size_t> all_nodes;
    for ( size_t i = 0; i < n_nodes; i++ )
    {
        if ( nodes_[i].has_value() )
            all_nodes.push_back( i );
    }

    auto post_dominator_table = EvaluatePostDominatorTable( end_idx, all_nodes );
    auto ipost_dominators     = EvaluateImmediatePostDominators( end_idx, all_nodes, post_dominator_table );

    return BuildPostDominatorTree( end_idx, all_nodes, ipost_dominators );
}

template<typename ValueType>
std::vector<std::vector<size_t>>
Dag<ValueType>::EvaluateDominatorTable( size_t start_idx, const std::vector<size_t>& all_nodes ) const
{
    const size_t n_nodes = nodes_.size();

    std::vector<std::vector<size_t>> dominator_table( n_nodes );

    for ( size_t node_idx : all_nodes )
    {
        dominator_table[node_idx] = all_nodes;
    }

    dominator_table[start_idx] = std::vector<size_t>{ start_idx };

    bool is_changing = false;
    do
    {
        detail::DumpDominatorTable( dominator_table );

        is_changing = false;
        for ( size_t node_idx : all_nodes )
        {
            if ( node_idx == start_idx )
                continue;

            const auto& preds = nodes_[node_idx].value().GetPreds();

            DLOG_F( INFO, "Preds of %zu:", node_idx );
            detail::DumpVector( preds );

            auto union_of_pred_dominators = detail::IntersectionOfPredDominators( preds, dominator_table );

            auto vector_union = detail::VectorUnion( { node_idx }, union_of_pred_dominators );

            if ( !detail::HaveSameElements( vector_union, dominator_table[node_idx] ) )
                is_changing = true;

            dominator_table[node_idx] = std::move( vector_union );
        }

    } while ( is_changing );

    return dominator_table;
}

template<typename ValueType>
std::vector<std::vector<size_t>>
Dag<ValueType>::EvaluatePostDominatorTable( size_t end_idx, const std::vector<size_t>& all_nodes ) const
{
    const size_t n_nodes = nodes_.size();

    std::vector<std::vector<size_t>> post_dominator_table( n_nodes );

    for ( size_t node_idx : all_nodes )
    {
        post_dominator_table[node_idx] = all_nodes;
    }

    post_dominator_table[end_idx] = std::vector<size_t>{ end_idx };

    bool is_changing = false;
    do
    {
        detail::DumpDominatorTable( post_dominator_table );

        is_changing = false;
        for ( size_t node_idx : all_nodes )
        {
            if ( node_idx == end_idx )
                continue;

            const auto& succs = nodes_[node_idx].value().GetSuccs();

            DLOG_F( INFO, "Succs of %zu:", node_idx );
            detail::DumpVector( succs );

            auto intersection_of_succ_post_dominators =
                detail::IntersectionOfPredDominators( succs, post_dominator_table );

            auto vector_union = detail::VectorUnion( { node_idx }, intersection_of_succ_post_dominators );

            if ( !detail::HaveSameElements( vector_union, post_dominator_table[node_idx] ) )
                is_changing = true;

            post_dominator_table[node_idx] = std::move( vector_union );
        }

    } while ( is_changing );

    return post_dominator_table;
}

template<typename ValueType>
std::vector<size_t>
Dag<ValueType>::EvaluateImmediateDominators( size_t                                  start_idx,
                                             const std::vector<size_t>&              all_nodes,
                                             const std::vector<std::vector<size_t>>& dominator_table ) const
{
    const size_t n_nodes = nodes_.size();

    std::vector<size_t> idominators( n_nodes, SIZE_MAX );
    idominators[start_idx] = start_idx;

    for ( size_t node_idx : all_nodes )
    {
        if ( node_idx == start_idx )
            continue;

        const auto& doms = dominator_table[node_idx];

        for ( size_t dom_idx = 0; dom_idx < doms.size(); dom_idx++ )
        {
            const size_t cand = doms[dom_idx];
            if ( cand == node_idx )
                continue;

            bool cand_dominates_another_strict_dom = false;

            for ( size_t i = 0; i < doms.size(); i++ )
            {
                const size_t other = doms[i];
                if ( other == node_idx || other == cand )
                    continue;

                const auto& other_doms = dominator_table[other];
                if ( std::find( other_doms.begin(), other_doms.end(), cand ) != other_doms.end() )
                {
                    cand_dominates_another_strict_dom = true;
                    break;
                }
            }

            if ( !cand_dominates_another_strict_dom )
            {
                idominators[node_idx] = cand;
                break;
            }
        }
    }

    detail::DumpVector( idominators );
    return idominators;
}

template<typename ValueType>
std::vector<size_t>
Dag<ValueType>::EvaluateImmediatePostDominators( size_t                                  end_idx,
                                                 const std::vector<size_t>&              all_nodes,
                                                 const std::vector<std::vector<size_t>>& post_dominator_table ) const
{
    const size_t n_nodes = nodes_.size();

    std::vector<size_t> ipost_dominators( n_nodes, SIZE_MAX );
    ipost_dominators[end_idx] = end_idx;

    for ( size_t node_idx : all_nodes )
    {
        if ( node_idx == end_idx )
            continue;

        const auto& post_doms = post_dominator_table[node_idx];

        for ( size_t post_dom_idx = 0; post_dom_idx < post_doms.size(); post_dom_idx++ )
        {
            const size_t cand = post_doms[post_dom_idx];
            if ( cand == node_idx )
                continue;

            bool cand_post_dominates_another_strict_post_dom = false;

            for ( size_t i = 0; i < post_doms.size(); i++ )
            {
                const size_t other = post_doms[i];
                if ( other == node_idx || other == cand )
                    continue;

                const auto& other_post_doms = post_dominator_table[other];
                if ( std::find( other_post_doms.begin(), other_post_doms.end(), cand ) != other_post_doms.end() )
                {
                    cand_post_dominates_another_strict_post_dom = true;
                    break;
                }
            }

            if ( !cand_post_dominates_another_strict_post_dom )
            {
                ipost_dominators[node_idx] = cand;
                break;
            }
        }
    }

    detail::DumpVector( ipost_dominators );
    return ipost_dominators;
}

template<typename ValueType>
Dag<ValueType>
Dag<ValueType>::BuildDominatorTree( size_t                     start_idx,
                                    const std::vector<size_t>& all_nodes,
                                    const std::vector<size_t>& idominators ) const
{
    const size_t n_nodes = nodes_.size();

    Dag<ValueType>                   dom_tree;
    std::vector<std::vector<size_t>> tree_succs( n_nodes );

    for ( size_t node_idx : all_nodes )
    {
        if ( node_idx == start_idx )
            continue;

        const size_t parent = idominators[node_idx];
        if ( parent == SIZE_MAX )
            continue;

        tree_succs[parent].push_back( node_idx );
    }

    for ( size_t node_idx : all_nodes )
    {
        const auto& old_node = nodes_[node_idx].value();
        auto        succs    = tree_succs[node_idx];

        dom_tree.SetNode( node_idx, DagNode<ValueType>( old_node.GetValue(), std::move( succs ) ) );
    }

    dom_tree.ComputePreds();
    return dom_tree;
}

template<typename ValueType>
Dag<ValueType>
Dag<ValueType>::BuildPostDominatorTree( size_t                     end_idx,
                                        const std::vector<size_t>& all_nodes,
                                        const std::vector<size_t>& ipost_dominators ) const
{
    const size_t n_nodes = nodes_.size();

    Dag<ValueType>                   post_dom_tree;
    std::vector<std::vector<size_t>> tree_succs( n_nodes );

    for ( size_t node_idx : all_nodes )
    {
        if ( node_idx == end_idx )
            continue;

        const size_t parent = ipost_dominators[node_idx];
        if ( parent == SIZE_MAX )
            continue;

        tree_succs[parent].push_back( node_idx );
    }

    for ( size_t node_idx : all_nodes )
    {
        const auto& old_node = nodes_[node_idx].value();
        auto        succs    = tree_succs[node_idx];

        post_dom_tree.SetNode( node_idx, DagNode<ValueType>( old_node.GetValue(), std::move( succs ) ) );
    }

    post_dom_tree.ComputePreds();
    return post_dom_tree;
}

} // namespace dag

#pragma once

#include <vector>
#include <algorithm>
#include <utility>

namespace dag {

template<typename ValueType>
class DagNode {
  public:
    DagNode();
    DagNode( ValueType value, std::vector<size_t> succs );

    void
    SuccAdd( size_t pred );
    void
    PredecessorRemove( size_t pred );

    const ValueType&
    GetValue() const noexcept;
    const std::vector<size_t>&
    GetSuccs() const noexcept;
    const std::vector<size_t>&
    GetPreds() const noexcept;
    std::vector<size_t>&
    GetPreds() noexcept;

    void
    SetSuccs( std::vector<size_t> succs );
    void
    ClearPreds();
    void
    PredAdd( size_t pred );

    void
    SetValue( ValueType value );

  private:
    ValueType           value_;
    std::vector<size_t> succs_;
    std::vector<size_t> preds_;
};

// ========================| Implementation |========================

template<typename ValueType>
DagNode<ValueType>::DagNode( ValueType value, std::vector<size_t> succ )
    : value_( std::move( value ) ), succs_( std::move( succ ) ), preds_()
{
}

template<typename ValueType>
DagNode<ValueType>::DagNode() : value_( ValueType{} ), succs_(), preds_()
{
}

template<typename ValueType>
void
DagNode<ValueType>::SuccAdd( size_t pred )
{
    succs_.push_back( pred );
}

template<typename ValueType>
void
DagNode<ValueType>::PredecessorRemove( size_t pred )
{
    auto pos = std::find( succs_.begin(), succs_.end(), pred );
    if ( pos != succs_.end() )
    {
        succs_.erase( pos );
    }
}

template<typename ValueType>
void
DagNode<ValueType>::SetSuccs( std::vector<size_t> succs )
{
    succs_ = std::move( succs );
}

template<typename ValueType>
void
DagNode<ValueType>::ClearPreds()
{
    preds_.clear();
}

template<typename ValueType>
void
DagNode<ValueType>::PredAdd( size_t pred )
{
    preds_.push_back( pred );
}

template<typename ValueType>
const ValueType&
DagNode<ValueType>::GetValue() const noexcept
{
    return value_;
}

template<typename ValueType>
const std::vector<size_t>&
DagNode<ValueType>::GetSuccs() const noexcept
{
    return succs_;
}

template<typename ValueType>
const std::vector<size_t>&
DagNode<ValueType>::GetPreds() const noexcept
{
    return preds_;
}

template<typename ValueType>
std::vector<size_t>&
DagNode<ValueType>::GetPreds() noexcept
{
    return preds_;
}

template<typename ValueType>
void
DagNode<ValueType>::SetValue( ValueType value )
{
    value_ = std::move( value );
}

} // namespace dag

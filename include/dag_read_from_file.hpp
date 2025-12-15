#pragma once

#include "dag.hpp"
#include "dag_node.hpp"
#include <istream>

#include "loguru.hpp"

namespace dag {

namespace detail {

template<typename T>
DagNode<T>
DagReadLine( std::istream& stream_in )
{

    std::vector<size_t> succs;
    do
    {
        size_t succ = 0;
        if ( !( stream_in >> succ ) )
        {
            DLOG_F( WARNING, "Could not read node succ" );
            break;
        }

        succs.push_back( succ );
    } while ( stream_in.peek() != '\n' );

    return DagNode<T>( T{}, std::move( succs ) );
}

} // namespace detail

template<typename T>
Dag<T>
DagRead( std::istream& stream_in )
{
    Dag<T> dag;
    while ( !stream_in.eof() )
    {
        size_t index = 0;
        if ( !( stream_in >> index ) )
        {
            DLOG_F( WARNING, "Could not read node index" );
            break;
        }

        auto dag_node = detail::DagReadLine<T>( stream_in );
        dag.SetNode( index, dag_node );

        for ( size_t i = 0; i < dag_node.GetSuccs().size(); i++ )
        {
            size_t succ = dag_node.GetSuccs()[i];
            if ( dag.GetNode( succ ) == nullptr )
            {
                dag.SetNode( succ, DagNode<T>{} );
            }
        }

        DLOG_F( INFO, "Read node with index %zu with %zu succs: ", index, dag_node.GetSuccs().size() );
    }

    return dag;
}

} // namespace dag
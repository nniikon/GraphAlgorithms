#pragma once

#include "dag.hpp"
#include <ostream>
#include <string>
#include <fstream>
#include <iostream>

namespace dag {

namespace detail {

template<typename T>
void
DagJsonDumpNode( std::size_t index, const Dag<T>& dag, std::ostream& out_stream, std::size_t indent_level )
{
    const std::string indent( indent_level, '\t' );
    const std::string inner_indent( indent_level + 1, '\t' );

    const auto* dag_node = dag.GetNode( index );
    if ( !dag_node )
    {
        return;
    }
    const auto succ = dag_node->GetSuccs();

    out_stream << indent << "{\n";
    out_stream << inner_indent << "\"id\": " << index;

    if ( !succ.empty() )
    {
        out_stream << ",\n";
        out_stream << inner_indent << "\"succ\": [\n";

        for ( std::size_t i = 0; i < succ.size(); ++i )
        {
            DagJsonDumpNode<T>( succ[i], dag, out_stream, indent_level + 2 );
            if ( i + 1 < succ.size() )
            {
                out_stream << ",\n";
            } else
            {
                out_stream << '\n';
            }
        }

        out_stream << inner_indent << "]";
    } else
    {
        out_stream << '\n';
    }

    out_stream << '\n' << indent << "}";
}

} // namespace detail

template<typename T>
void
DagJsonDump( std::size_t root_index, const Dag<T>& dag, std::ostream& out_stream )
{
    detail::DagJsonDumpNode<T>( root_index, dag, out_stream, 0 );
    out_stream << '\n';
}

template<typename T>
void
DagJsonDump( std::size_t root_index, const Dag<T>& dag, const std::string& json_name )
{
    std::ofstream out_stream( json_name );
    detail::DagJsonDumpNode<T>( root_index, dag, out_stream, 0 );
    out_stream << '\n';
}

} // namespace dag

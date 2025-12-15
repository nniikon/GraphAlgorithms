#include "dag.hpp"
#include "dag_read_from_file.hpp"
#include "dag_text_dump.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>

int
main( int argc, char** argv )
{
    loguru::init( argc, argv );

    dag::Dag<int> dag = dag::DagRead<int>( std::cin );

    ssize_t start_index_err = dag.AddStart();
    if ( start_index_err == -1 )
    {
        std::cerr << "Graph is cyclic\n";
        return 1;
    }
    size_t start_index = static_cast<size_t>( start_index_err );

    size_t end_index = dag.AddEnd();

    dag::DagJsonDump( start_index, dag, "graph_initial.json" );

    bool is_acyclic = dag.IsAcyclic( start_index );
    if ( !is_acyclic )
    {
        std::cerr << "Graph is cyclic\n";
        return 1;
    }

    auto sorted_indices = dag.TopSort();
    dag.Rebuild( sorted_indices );

    start_index = static_cast<size_t>( dag.AddStart() );
    end_index   = static_cast<size_t>( dag.AddEnd() );

    dag::DagJsonDump( start_index, dag, "graph_topsorted.json" );
    const auto dominator_tree      = dag.CreateDominatorTree( start_index );
    const auto post_dominator_tree = dag.CreatePostDominatorTree( end_index );

    dag::DagJsonDump( start_index, dominator_tree, "dominator_tree.json" );
    dag::DagJsonDump( end_index, post_dominator_tree, "postdominator_tree.json" );

}

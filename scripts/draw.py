import json
import argparse
from graphviz import Digraph


def build_edges(node, edges):
    node_id = node["id"]
    for succ in node.get("succ", []):
        succ_id = succ["id"]
        edges.add((node_id, succ_id))
        if "succ" in succ:
            build_edges(succ, edges)


def dag_from_json(json_obj, fmt):
    edges = set()
    build_edges(json_obj, edges)

    dot = Digraph(format=fmt)
    nodes = set()

    for u, v in edges:
        nodes.add(u)
        nodes.add(v)
        dot.edge(str(u), str(v))

    for n in nodes:
        dot.node(str(n))

    return dot


def main():
    parser = argparse.ArgumentParser(
        description="Draw a dag from json"
    )
    parser.add_argument("-i", "--input", required=True, help="Path to json")
    parser.add_argument(
        "-f", "--format", default="png", help="Output format (png, svg, pdf, ...)"
    )
    parser.add_argument(
        "-o", "--output", default="dag_graph", help="Output basename"
    )

    args = parser.parse_args()

    with open(args.input, "r") as f:
        data = json.load(f)

    dot = dag_from_json(data, args.format)
    output_path = dot.render(args.output, cleanup=True)
    print(f"Saved graph to: {output_path}")


if __name__ == "__main__":
    main()

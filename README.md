# Graphs

A graph algorithms project featuring topological sorting, building dominator and postdominator trees.

## Clone & Build

```
git clone https://github.com/nniikon/GraphAlgorithms --recursive
cd GraphAlgorithms
```

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## Run example

Read example from a file:

```
cat example.txt | ./build/graphs
```

This generates four json files representing graph at different stages:

- `graph_initial.json`
- `graph_topsorted.json`
- `dominator_tree.json`
- `post_dominator_tree.json`

## Render with Graphviz

Install the Python graphviz package:
```
pip install graphviz
```

Render the graphs to PNG:

```
python scripts/draw.py -i graph_initial.json -o graph_initial -f png
python scripts/draw.py -i graph_topsorted.json -o graph_topsorted -f png
python scripts/draw.py -i dominator_tree.json -o dominator_tree -f png
python scripts/draw.py -i postdominator_tree.json -o postdominator_tree -f png
```

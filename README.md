THIS PROJECT IS PART OF A UNIVERSITY ASSIGNMENT

# Graph Visualizer
This project is just a tool that draws a specified graph

# Usage
You just supply the source graph in the .in file in the directory
and the program will read it and display, if there is anything wrong in the
formatting it will just blink with a red color instead


the graph should be supplied starting with the number of vertices
then the number of edges, and then followed by the edges then selves in the form
of two numbers a, b meaning a is connect to b. 
OBS: check the default .in supplied to better understand

# Compilation
This project currently only compiles on linux and has a dependency on
libx11, on ubuntu it should be enough to use:
```
sudo apt install libx11-dev
make app
```


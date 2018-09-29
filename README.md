## Dana Compiler

We used below versions:
* gcc 7.3
* g++ 7.3
* bison 3.0.4
* flex 2.6.4
* llvm 6.0.0

For a successful build use **make new**

If we need to use Layout edition we add **-l argument** in the command line so:

`./do.sh -l < example.eds`

Default is begin end without any argument

Also we have **-o (optimize) -f (final code in standard output) -i (intermediate code in standard output)**
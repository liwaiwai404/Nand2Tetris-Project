// push constant 111
@111
D=A
@SP
A=M
M=D
@SP
M=M+1
// push constant 333
@333
D=A
@SP
A=M
M=D
@SP
M=M+1
// push constant 888
@888
D=A
@SP
A=M
M=D
@SP
M=M+1
// pop static 8
@SP
AM=M-1
D=M
@Code_File_StaticTest.8
M=D
// pop static 3
@SP
AM=M-1
D=M
@Code_File_StaticTest.3
M=D
// pop static 1
@SP
AM=M-1
D=M
@Code_File_StaticTest.1
M=D
// push static 3
@Code_File_StaticTest.3
D=M
@SP
A=M
M=D
@SP
M=M+1
// push static 1
@Code_File_StaticTest.1
D=M
@SP
A=M
M=D
@SP
M=M+1
// sub
@SP
AM=M-1
D=M
@SP
AM=M-1
D=M-D
@SP
A=M
M=D
@SP
M=M+1
// push static 8
@Code_File_StaticTest.8
D=M
@SP
A=M
M=D
@SP
M=M+1
// add
@SP
AM=M-1
D=M
@SP
AM=M-1
D=D+M
@SP
A=M
M=D
@SP
M=M+1

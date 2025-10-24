// 程序：Mult.asm
// 计算：RAM[2] = RAM[0] * RAM[1]
// 用法：将值放入R0和R1中
    //R2=0
    @R2
    M=0

    // if (R0 == 0) goto END
    @R0
    D=M
    @END
    D;JEQ

    // if (R1 == 0) goto END
    @R1
    D=M
    @END
    D;JEQ

    // for (i=1....R1) R2 = R0 + R0 + R0 + ......
    // i = 1
    @i
    M=1
(LOOP)
    // if (i > R1) goto END
    @i
    D=M
    @R1
    D=D-M
    @END
    D;JGT

    // R2 = R2 + R0
    @R2
    D=M
    @R0
    D=D+M
    @R2
    M=D

    // i = i + 1
    @i
    M=M+1

    // goto LOOP
    @LOOP
    0;JMP
(END)
    @END
    0;JMP

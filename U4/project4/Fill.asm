// 程序：Fill.asm
// 计算：if (KBD > 0) SCREEN = BLACK else SCREEN = WHITE

(CHECK)
    // if (KBD > 0) goto BLACK else goto WHITE
    @KBD
    D=M
    @BLACK
    D;JGT
    @WHITE
    0;JMP

(WHITE)
    // i = 0;
    @i
    M=0
    (ALOOP)
        // if (i == 8192) goto CHECK
        @8192
        D=A
        @i
        D=M-D
        @CHECK
        D;JEQ

        // SCREEN[i] = 0 
        @i
        D=M
        @SCREEN
        A=D+A
        M=0

        // i = i + 1
        @i
        M=M+1

        // goto ALOOP
        @ALOOP
        0;JMP

(BLACK)
    // i = 0;
    @i
    M=0
    (BLOOP)
        // if (i == 8192) goto CHECK
        @8192
        D=A
        @i
        D=M-D
        @CHECK
        D;JEQ

        // SCREEN[i] = -1 
        @i
        D=M
        @SCREEN
        A=D+A
        M=-1

        // i = i + 1
        @i
        M=M+1

        // goto BLOOP
        @BLOOP
        0;JMP


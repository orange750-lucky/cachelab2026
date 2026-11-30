#include "cachelab.h"

#define BLOCK 4

void gemm_case0(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  reg c00 = 0, c01 = 0, c10 = 0, c11 = 0;
  for (reg k = 0; k < 2; ++k) {
    reg a0 = A[k], a1 = A[2 + k];
    reg b0 = B[k * 2], b1 = B[k * 2 + 1];
    c00 += a0 * b0; c01 += a0 * b1;
    c10 += a1 * b0; c11 += a1 * b1;
  }
  C[0] = c00; C[1] = c01; C[2] = c10; C[3] = c11;
}

#define GEMM_BLOCK4(A, B, C, STRIDE_A, STRIDE_B, STRIDE_C, KMAX) \
  do { \
    reg c00=0,c01=0,c02=0,c03=0,c10=0,c11=0,c12=0,c13=0; \
    reg c20=0,c21=0,c22=0,c23=0,c30=0,c31=0,c32=0,c33=0; \
    for (reg k=0;k<(KMAX);++k) { \
      reg a0=(A)[0*(STRIDE_A)+k], a1=(A)[1*(STRIDE_A)+k]; \
      reg a2=(A)[2*(STRIDE_A)+k], a3=(A)[3*(STRIDE_A)+k]; \
      reg b0=(B)[k*(STRIDE_B)+0], b1=(B)[k*(STRIDE_B)+1]; \
      reg b2=(B)[k*(STRIDE_B)+2], b3=(B)[k*(STRIDE_B)+3]; \
      c00+=a0*b0;c01+=a0*b1;c02+=a0*b2;c03+=a0*b3; \
      c10+=a1*b0;c11+=a1*b1;c12+=a1*b2;c13+=a1*b3; \
      c20+=a2*b0;c21+=a2*b1;c22+=a2*b2;c23+=a2*b3; \
      c30+=a3*b0;c31+=a3*b1;c32+=a3*b2;c33+=a3*b3; \
    } \
    (C)[0*(STRIDE_C)+0]=c00;(C)[0*(STRIDE_C)+1]=c01;(C)[0*(STRIDE_C)+2]=c02;(C)[0*(STRIDE_C)+3]=c03; \
    (C)[1*(STRIDE_C)+0]=c10;(C)[1*(STRIDE_C)+1]=c11;(C)[1*(STRIDE_C)+2]=c12;(C)[1*(STRIDE_C)+3]=c13; \
    (C)[2*(STRIDE_C)+0]=c20;(C)[2*(STRIDE_C)+1]=c21;(C)[2*(STRIDE_C)+2]=c22;(C)[2*(STRIDE_C)+3]=c23; \
    (C)[3*(STRIDE_C)+0]=c30;(C)[3*(STRIDE_C)+1]=c31;(C)[3*(STRIDE_C)+2]=c32;(C)[3*(STRIDE_C)+3]=c33; \
  } while (0)

#define GEMM_BLOCK3(A, B, C, STRIDE_A, STRIDE_B, STRIDE_C, KMAX) \
  do { \
    reg c00=0,c01=0,c02=0,c10=0,c11=0,c12=0,c20=0,c21=0,c22=0; \
    for (reg k=0;k<(KMAX);++k) { \
      reg a0=(A)[k], a1=(A)[1*(STRIDE_A)+k], a2=(A)[2*(STRIDE_A)+k]; \
      reg b0=(B)[k*(STRIDE_B)], b1=(B)[k*(STRIDE_B)+1], b2=(B)[k*(STRIDE_B)+2]; \
      c00+=a0*b0;c01+=a0*b1;c02+=a0*b2; \
      c10+=a1*b0;c11+=a1*b1;c12+=a1*b2; \
      c20+=a2*b0;c21+=a2*b1;c22+=a2*b2; \
    } \
    (C)[0]=c00;(C)[1]=c01;(C)[2]=c02; \
    (C)[1*(STRIDE_C)]=c10;(C)[1*(STRIDE_C)+1]=c11;(C)[1*(STRIDE_C)+2]=c12; \
    (C)[2*(STRIDE_C)]=c20;(C)[2*(STRIDE_C)+1]=c21;(C)[2*(STRIDE_C)+2]=c22; \
  } while (0)

void gemm_case1(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  for (reg i=0;i<16;i+=BLOCK) for (reg j=0;j<16;j+=BLOCK)
    GEMM_BLOCK4(A+i*16, B+j, C+i*16+j, 16, 16, 16, 16);
}

void gemm_case2(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  for (reg i=0;i<32;i+=BLOCK) for (reg j=0;j<32;j+=BLOCK)
    GEMM_BLOCK4(A+i*32, B+j, C+i*32+j, 32, 32, 32, 32);
}

void gemm_case3(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  for (reg i=0;i<24;i+=BLOCK) for (reg j=0;j<24;j+=BLOCK)
    GEMM_BLOCK4(A+i*41, B+j, C+i*27+j, 41, 27, 27, 41);

  for (reg i=0;i<24;i+=3)
    GEMM_BLOCK3(A+i*41, B+24, C+i*27+24, 41, 27, 27, 41);
  for (reg j=0;j<24;j+=3)
    GEMM_BLOCK3(A+24*41, B+j, C+24*27+j, 41, 27, 27, 41);
  GEMM_BLOCK3(A+24*41, B+24, C+24*27+24, 41, 27, 27, 41);
}

#undef GEMM_BLOCK4
#undef GEMM_BLOCK3
#undef BLOCK

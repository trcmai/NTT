`timescale 1ns / 1ps

module ntt_pipe#(parameter N = 8)(
    input wire i_clk,i_rst,i_valid,

    input wire [N*17 - 1 : 0] x, 
    output wire [N*17 - 1 : 0] f,
    output wire o_valid
);
localparam LG_N = $clog2(N);

function [LG_N - 1 : 0] rev; 
    input [LG_N - 1 : 0] i; 
    integer b;
    begin
        for (b = 0; b < LG_N; b = b + 1)
            rev[b] = i[LG_N - 1 - b];
    end
endfunction 

//Shuffle [0 1 2 3 4 5 6 7] -> [0 4 2 6 1 5 3 7]
genvar i,j,len,k;
wire[N*17 - 1 : 0] y; 
generate
    for(j = 0;j < N;j = j + 1) begin: g_shuf
        assign y[j*17 +: 17] = x[rev(j)*17 +: 17];
    end
endgenerate

//log2N layer computation, fully unroll
wire [(LG_N+1)*N*17-1:0] st;
reg  [(LG_N+1)*N*17-1:0] reg_st;
assign st[N*17-1:0] = y;

generate 
for(len = 0;len < LG_N;len = len + 1) begin: ntt_lay
    localparam LEN = 2 << len;
    for(i = 0;i < N;i = i + LEN) begin: ntt_blk 
        for(k = 0;k < LEN/2;k = k + 1) begin: ntt_idx 
            butterfly#(.S((32/LEN) * k)) u_bf(
                .u(reg_st[(len * N + i + k)*17 +: 17]),
                .v(reg_st[(len * N + i + k + LEN/2)*17 +: 17]),
                .top(st[((len+1) * N + i + k)*17 +: 17]),
                .bot(st[((len+1) * N + i + k + LEN/2)*17 +: 17])
            );
        end
    end
end
endgenerate 

reg [LG_N:0] vld;
always @(posedge i_clk) begin 
    if(i_rst) 
        vld <= 0;
    else 
        vld <= (vld<<1) | i_valid;
    reg_st <= st;
end

assign f = reg_st[LG_N*N*17 +: N*17];
assign o_valid = vld[LG_N];

endmodule
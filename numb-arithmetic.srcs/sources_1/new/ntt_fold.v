`timescale 1ns / 1ps

module mul_pow2_fold#(parameter [16:0] q = 17'd65537)(
    input wire[16:0] x, 
    input wire[3:0] S,//S is guaranteed to be less than 16
    output wire[16:0] res
);

    function [16:0] reduce_f;
        input [31:0] v;
        reg [16:0] tmp;
            begin
                tmp = v[15:0] - v[31:16];
                reduce_f = (v[15:0] < v[31:16]) ? tmp + q : tmp;
            end
    endfunction

    wire [31:0] shifted = {15'd0, x} << S;
    wire [16:0] r = reduce_f(shifted);
    assign res = r;
endmodule

module butterfly_fold#(parameter [16:0] q = 17'd65537)(
    input wire [16:0] u,v,
    input wire [3:0] S,
    output wire [16:0] top,bot
);

wire[16:0] t; 
mul_pow2_fold #(.q(q)) bf_inst(
    .x(v),.S(S),.res(t)
);
mod_add #(.q(q)) bfa_inst(.a(u),.b(t),.res(top));
mod_sub #(.q(q)) bfs_inst(.a(u),.b(t),.res(bot));

endmodule 

module ntt_fold#(parameter N = 8)(
    input wire i_clk,i_rst,i_valid,
    input wire[N*17 - 1 : 0] x, 

    output wire[N*17 - 1 : 0] f, 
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

//Declaration
reg [N*17-1:0] row;
wire [N*17 - 1 : 0] nxt_row;

localparam SW   = (LG_N < 2) ? 1 : $clog2(LG_N);
reg [SW-1: 0] stage;
reg vld;

localparam IDLE = 1'b0; 
localparam RUN = 1'b1; 


//Butterfly
genvar b,i; 
generate 
for(b = 0;b < N/2;b = b + 1) begin: s_bf
    wire [3:0] s_b;

    //s_b = \sum_{i < s} b[i] * 2^{3-i}
    for(i = 0;i < 4;i = i + 1) begin: g_s
        assign s_b[3-i] = ((b >> i) & 1) & (stage > i);
    end 

    butterfly_fold u_bff(
        .u(row[b*17 +: 17]),
        .v(row[(b + N/2)*17 +: 17]),
        .S(s_b),
        .top(nxt_row[(2*b)*17 +: 17]),
        .bot(nxt_row[(2*b+1)*17 +: 17])
    );
end

endgenerate 


//Move to nxt stage
reg cur_state,nxt_state; 

//Reg process
always @(posedge i_clk) begin 
    if(i_rst)
        cur_state <= IDLE; 
    else
        cur_state <= nxt_state;
end

//State trans 
always@(*) begin 
    nxt_state = cur_state; 
    case(cur_state)
        IDLE: if(i_valid) nxt_state = RUN;
        RUN:  if(stage == LG_N - 1) nxt_state = IDLE; 
        default: nxt_state = IDLE;
    endcase
end

always@(posedge i_clk) begin 
    if(i_rst) begin 
        stage <= 0;
        vld <= 0;
    end
    else begin 
        vld <= 0;
        case(cur_state)
            //Initialize row[0] = x
            IDLE: if(i_valid) begin 
                row <= x; 
                stage <= 0;
            end
            RUN: begin 
                row <= nxt_row; 
                if(stage == LG_N - 1) begin 
                    vld <= 1;
                    stage <= 0; 
                end
                else stage <= stage + 1;
            end
        endcase 
    end
end

//Shuffle to original -> output
genvar j; 
generate 
    for(j = 0;j < N;j = j + 1) begin: g_shuf
        assign f[j*17 +: 17] = row[rev(j)*17 +: 17];
    end
endgenerate

assign o_valid = vld;

endmodule
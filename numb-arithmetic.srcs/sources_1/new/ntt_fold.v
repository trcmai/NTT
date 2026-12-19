`timescale 1ns / 1ps

 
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
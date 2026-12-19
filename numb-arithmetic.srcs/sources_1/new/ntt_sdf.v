`timescale 1ns / 1ps

module ntt_sdf#(parameter N = 8)(
    input wire i_clk, i_rst,i_valid, 
    input wire[16:0] x,

    output wire[16:0] f,
    output wire o_valid
);

localparam LG_N = $clog2(N);

reg [LG_N - 1 : 0] idx; 
always @(posedge i_clk) begin 
    if(i_rst)  
        idx <= 0; 
    else 
        if(i_valid) begin 
            if(idx == N - 1) idx <= 0;
            else idx <= idx + 1; 
        end
end

/*
One x[i] per clk cycle 
-> Each layer need one ring buffer acted like queue 
*/

genvar lg; 
wire [17*(LG_N + 1) - 1 : 0] st;
assign st[0 +: 17] = x; 

//Butterfly block
generate 
    for(lg = 0;lg < LG_N;lg = lg + 1) begin: g_stg
        //butterfly(x[i],x[i + 2^{(LG_N -1) - lg}]) -> (x[i],x[i + D])
        //D = 2^{LG_N - 1 - lg} = N/2^{lg+1} = N >> (lg + 1) 
        
        localparam D = N >> (lg + 1); 
        localparam LG_D = LG_N - 1 - lg; 

        reg [16:0] qu [0:D-1];
        
        //check if v = x[i + 2^{...}] exists yet
        wire is_v = idx[LG_D]; 
        wire [LG_N-1:0] qu_idx = idx & (D - 1); //D - 1 = mask 
        
        //S = 32/len * k = 32/2D * K = 2^{5 - (LG_D + 1)} * qu_idx = 2^{4 - LG_D} * qu_idx
        wire [3:0] S = qu_idx << (4 - LG_D); 
        wire [16:0] u = qu[qu_idx];

        wire [16:0] top,bot; 
        butterfly_dif u_bf(
            .u(u),.v(st[lg*17 +: 17]),
            .S(S),
            .top(top),.bot(bot)
        );

        assign st[(lg + 1)*17 +: 17] = is_v ? top : u;
        always @(posedge i_clk) begin 
            if(i_valid) 
                qu[qu_idx] <= (is_v ? bot : st[lg*17 +: 17]);
        end
    end 
endgenerate

reg is_calc,vld; 
reg [16:0] f_reg;
always @(posedge i_clk) begin 
    if(i_rst) begin 
        is_calc <= 0;
        vld <= 0; 
    end
    else begin 
        vld <= i_valid & (is_calc | (idx == N - 1)); 
        if(i_valid) begin 
            if(idx == N - 1) is_calc <= 1; 
            f_reg <= st[LG_N*17 +: 17];
        end
    end
end

assign o_valid = vld;
assign f = f_reg;

endmodule
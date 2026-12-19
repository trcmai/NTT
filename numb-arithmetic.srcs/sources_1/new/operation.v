`timescale 1ns / 1ps

module mod_add#(parameter [16:0] q = 17'd65537)(
    input wire [16:0] a,b,
    output wire [16:0] res  
);
    wire [17:0] tmp_sum = a + b; 
    assign res = (tmp_sum >= q ? tmp_sum - q : tmp_sum);
endmodule

module mod_sub#(parameter [16:0] q = 17'd65537)(
    input wire [16:0] a,b,
    output wire [16:0] res
);
    wire [16:0] tmp_sub = a - b; 
    assign res = (a < b ? tmp_sub + q : tmp_sub);
endmodule 

module reduce#(parameter [16:0] q = 17'd65537)(
    input wire[31:0] x, 
    output wire[16:0] res
);
    wire [16:0] tmp = (x & 16'hffff) - (x >> 16);
    assign res = ((x & 16'hffff) < (x >> 16) ? tmp + q : tmp);
endmodule

module mul_pow2#(parameter S = 0, parameter [16:0] q = 17'd65537)(
    input wire[16:0] x,
    output wire[16:0] res
);
    localparam SH = (S < 16) ? S : S - 16;

    function [16:0] reduce_f;
        input [31:0] v;
        reg [16:0] tmp;
            begin
                tmp = v[15:0] - v[31:16];
                reduce_f = (v[15:0] < v[31:16]) ? tmp + q : tmp;
            end
    endfunction

    wire [31:0] shifted = {15'd0, x} << SH;
    wire [16:0] r = reduce_f(shifted);
    assign res = (S < 16) ? r : (r == 0 ? 17'd0 : q - r);
endmodule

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


module butterfly_dif#(parameter [16:0] q = 17'd65537)(
    input wire [16:0] u,v,
    input wire [3:0] S,
    output wire [16:0] top,bot
);

wire[16:0] t; 
mod_add #(.q(q)) bfa_inst(.a(u),.b(v),.res(top));
mod_sub #(.q(q)) bfs_inst(.a(u),.b(v),.res(t));
mul_pow2_fold #(.q(q)) bf_inst(
    .x(t),.S(S),.res(bot)
);

endmodule
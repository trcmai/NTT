`timescale 1ns / 1ps

module butterfly#(parameter S = 0,parameter [16:0] q = 17'd65537)(
    input wire  [16:0] u,v, 
    output wire [16:0] top,bot
);
/*
Butterfly operation 
In: u,v Out: top,bot 

a = mul_pow2#(S = S)(v)
top = u + t^s * v = mod_add(u,a) 
bot = u - t^s * v = mod_sub(u,a)
*/

wire [16:0] a; 
mul_pow2 #(.S(S),.q(q)) butterfly_inst(
    .x(v),.res(a)
);

mod_add #(.q(q)) butterfly_add_inst(.a(u),.b(a),.res(top));
mod_sub #(.q(q)) butterfly_sub_inst(.a(u),.b(a),.res(bot));

endmodule
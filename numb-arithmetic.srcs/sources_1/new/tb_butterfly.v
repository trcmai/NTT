`timescale 1ns/1ps
module tb_butterfly;
    localparam Q = 65537;
    reg  [16:0] u, v;
    wire [16:0] t0, b0, t4, b4, t8, b8, t12, b12, t16, b16, t28, b28;
    integer i, err;
    reg [63:0] tw, et, eb;

    butterfly #(.S(0))  u0 (.u(u), .v(v), .top(t0),  .bot(b0));
    butterfly #(.S(4))  u4 (.u(u), .v(v), .top(t4),  .bot(b4));
    butterfly #(.S(8))  u8 (.u(u), .v(v), .top(t8),  .bot(b8));
    butterfly #(.S(12)) u12(.u(u), .v(v), .top(t12), .bot(b12));
    butterfly #(.S(16)) u16(.u(u), .v(v), .top(t16), .bot(b16));
    butterfly #(.S(28)) u28(.u(u), .v(v), .top(t28), .bot(b28));

    task check(input integer s, input [16:0] gt, input [16:0] gb);
        begin
            tw = ({47'd0, v} << s) % Q;
            et = (u + tw) % Q;
            eb = (u + Q - tw) % Q;
            if (gt !== et[16:0] || gb !== eb[16:0]) begin
                err = err + 1;
                if (err <= 5) $display("S=%0d u=%0d v=%0d got top=%0d bot=%0d exp top=%0d bot=%0d", s, u, v, gt, gb, et, eb);
            end
        end
    endtask

    initial begin
        err = 0;
        for (i = 0; i < 500000; i = i + 1) begin
            u = $urandom % Q; v = $urandom % Q;
            if (i < 4) begin u = (i & 1) ? 65536 : 0; v = (i & 2) ? 65536 : 0; end
            #1;
            check(0, t0, b0); check(4, t4, b4); check(8, t8, b8);
            check(12, t12, b12); check(16, t16, b16); check(28, t28, b28);
        end
        $display("butterfly: %0d errors", err);
        if (err == 0) $display("ALL TESTS PASSED"); else $display("SOME TESTS FAILED");
        $finish;
    end
endmodule
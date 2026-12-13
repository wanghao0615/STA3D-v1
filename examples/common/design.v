module demo(input clk, input in, output out);
  wire cross_die;
  INV_bottom b0 (.A(in), .Y(cross_die));
  INV_upper t0 (.A(cross_die), .Y(out));
endmodule

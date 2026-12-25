// One dot of the kolam. near is the 3x3 block around it, row by row, itself in the middle.
// It holds a flower next if three neighbours do, or if two do and it already did.
module life (
  input  wire [8:0] near,
  output wire       next
);
  wire [3:0] count = near[0] + near[1] + near[2] + near[3] + near[5] + near[6] + near[7] + near[8];
  assign next = count == 4'd3 || (count == 4'd2 && near[4]);
endmodule

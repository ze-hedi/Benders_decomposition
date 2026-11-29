NAME          SUBCSTR
ROWS
 N  obj
 G  dem
 G  y_min
 L  y_max
 E  x_y_fix
COLUMNS
    x         dem       1              x_y_fix   1
    y         obj       2              dem       1
    y         y_min     1              y_max     1
    y         x_y_fix   1
RHS
    rhs       dem       5              y_min     4
    rhs       y_max     7              x_y_fix   9
BOUNDS
 FR BND       x
ENDATA

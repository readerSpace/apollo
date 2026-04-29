set datafile separator comma
set terminal windows size 1600,1200
set grid
set key left top
set tics out
set border linewidth 1.2
set label 1 "No Apollo 11 time-aligned reference rows were found in reference_data/apollo11_reference_data.csv" at screen 0.5,0.97 center

set multiplot layout 2,2 rowsfirst title "Apollo 11 Reference vs Simulation"

set xlabel "Time [s]"
set ylabel "Altitude [km]"
plot "apollo_heat.csv" using 1:2 with lines linewidth 2 lc rgb "#1f78b4" title "Simulation altitude"

set xlabel "Time [s]"
set ylabel "Velocity [m/s]"
plot "apollo_heat.csv" using 1:4 with lines linewidth 2 lc rgb "#66a61e" title "Simulation velocity"

set xlabel "Time [s]"
set ylabel "Gamma [deg]"
plot "apollo_heat.csv" using 1:5 with lines linewidth 2 lc rgb "#1b9e77" title "Simulation gamma"

set format y "%.1te"
set xlabel "Time [s]"
set ylabel "Heating rate [W/m^2]"
plot "apollo_heat.csv" using 1:10 with lines linewidth 2 lc rgb "#7570b3" title "Simulation q_conv"

unset multiplot

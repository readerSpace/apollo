set datafile separator comma
if (!exists("plot_terminal")) plot_terminal = "windows size 1800,1350"
if (!exists("plot_pause")) plot_pause = 1
eval(sprintf("set terminal %s", plot_terminal))
set grid
set key left top
set tics out
set border linewidth 1.2

set multiplot layout 3,3 rowsfirst title "Apollo 11 Reentry Phase 3 Summary"

unset logscale y
set format y "%.1te"
set xlabel "Altitude [km]"
set ylabel "Heat flux [W/m^2]"
set xrange [130:0]
plot "apollo_heat.csv" using 2:10 with lines linewidth 2 lc rgb "#d95f02" title "Convective heat flux", \
     "apollo_heat.csv" using 2:11 with lines linewidth 2 lc rgb "#7570b3" title "Shock-layer radiation", \
     "apollo_heat.csv" using 2:12 with lines linewidth 2 lc rgb "#e7298a" title "Re-radiation cooling", \
     "apollo_heat.csv" using 2:13 with lines linewidth 2 lc rgb "#1b9e77" title "Net heat flux", \
     "apollo_heat.csv" using 2:16 with lines linewidth 2 lc rgb "#a6761d" title "Ablation sink"

unset xrange
set xlabel "Time [s]"
set ylabel "Heat flux [W/m^2]"
plot "apollo_heat.csv" using 1:10 with lines linewidth 2 lc rgb "#d95f02" title "Convective heat flux", \
     "apollo_heat.csv" using 1:11 with lines linewidth 2 lc rgb "#7570b3" title "Shock-layer radiation", \
     "apollo_heat.csv" using 1:12 with lines linewidth 2 lc rgb "#e7298a" title "Re-radiation cooling", \
     "apollo_heat.csv" using 1:13 with lines linewidth 2 lc rgb "#1b9e77" title "Net heat flux", \
     "apollo_heat.csv" using 1:16 with lines linewidth 2 lc rgb "#a6761d" title "Ablation sink"

set format y "%g"
set xlabel "Time [s]"
set ylabel "Altitude [km]"
plot "apollo_heat.csv" using 1:2 with lines linewidth 2 lc rgb "#1f78b4" title "Altitude"

set xlabel "Time [s]"
set ylabel "Velocity [m/s]"
plot "apollo_heat.csv" using 1:4 with lines linewidth 2 lc rgb "#66a61e" title "Velocity"

set xlabel "Time [s]"
set ylabel "Temperature [K]"
plot "apollo_heat.csv" using 1:14 with lines linewidth 2 lc rgb "#d95f02" title "Surface temperature", \
     "apollo_heat.csv" using 1:15 with lines linewidth 2 lc rgb "#7570b3" title "Back-face temperature"

set xlabel "Time [s]"
set ylabel "G load [Earth-g]"
plot "apollo_heat.csv" using 1:23 with lines linewidth 2 lc rgb "#e6ab02" title "G load"

set xlabel "Time [s]"
set ylabel "Bank angle [deg]"
plot "apollo_heat.csv" using 1:22 with lines linewidth 2 lc rgb "#e7298a" title "Bank angle"

set xlabel "Time [s]"
set ylabel "Ablator thickness [m]"
plot "apollo_heat.csv" using 1:24 with lines linewidth 2 lc rgb "#1b9e77" title "Ablator thickness"

set xlabel "Time [s]"
set ylabel "Ablated mass [kg/m^2]"
plot "apollo_heat.csv" using 1:25 with lines linewidth 2 lc rgb "#7570b3" title "Ablated mass"

unset multiplot

if (plot_pause) pause mouse close
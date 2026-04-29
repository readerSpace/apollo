# Apollo 11 Reference Comparison

This report compares `apollo_heat.csv` against `reference_data/apollo11_reference_data.csv`.

Time-aligned reference rows found: 0

## entry_interface

| Metric | Reference | Simulation | Abs Error | Rel Error [%] | Context |
| --- | ---: | ---: | ---: | ---: | --- |
| altitude_km [km] | 121.862 | 121.92 | 0.0584 | 0.05 | Apollo 11 entry trajectory parameters / Entry interface |
| velocity_m_s [m/s] | 11032.1 | 11032.2 | 0.183 | 0.00 | Apollo 11 entry trajectory parameters / Entry interface |
| gamma_deg [deg] | -6.48 | -6.488 | -0.008 | 0.12 | Apollo 11 entry trajectory parameters / Entry interface |

## operational_summary

| Metric | Reference | Simulation | Abs Error | Rel Error [%] | Context |
| --- | ---: | ---: | ---: | ---: | --- |
| velocity_relative_m_s [m/s] | 10675.3 | 11032.2 | 356.921 | 3.34 | Operational lunar mission entry summary / Operational lunar mission entry |
| L_over_D [-] | 0.3 | 0.3 | 7.48454e-11 | 0.00 | Operational lunar mission entry summary / Operational lunar mission entry |
| reference_heating_rate_W_m2 [W/m^2] | 3.24797e+06 | 616698 | -2.63127e+06 | -81.01 | Operational lunar mission entry summary / Operational lunar mission entry |
| range_km [km] | 2772.44 | 11485.1 | 8712.63 | 314.26 | Operational lunar mission entry summary / Operational lunar mission entry |
| entry_time_s [s] | 929 | 1855.65 | 926.65 | 99.75 | Operational lunar mission entry summary / Operational lunar mission entry |


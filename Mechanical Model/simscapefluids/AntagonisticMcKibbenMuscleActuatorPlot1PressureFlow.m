% Code to plot simulation results from AntagonisticMcKibbenMuscleActuator
%% Plot Description:
%
% The plots below show the pressures across and mass flow rates through the
% 4-Way Directional Valve (G) for a given voltage signal.

% Copyright 2018 The MathWorks, Inc.

% Generate simulation results if they don't exist
if ~exist('simlog_AntagonisticMcKibbenMuscleActuator', 'var')
    sim('AntagonisticMcKibbenMuscleActuator')
end

% Reuse figure if it exists, else create new figure
if ~exist('h1_AntagonisticMcKibbenMuscleActuator', 'var') || ...
        ~isgraphics(h1_AntagonisticMcKibbenMuscleActuator, 'figure')
    h1_AntagonisticMcKibbenMuscleActuator = figure('Name', 'AntagonisticMcKibbenMuscleActuator');
end
figure(h1_AntagonisticMcKibbenMuscleActuator)
clf(h1_AntagonisticMcKibbenMuscleActuator)

plotPressureFlow(simlog_AntagonisticMcKibbenMuscleActuator)

% Create plots from simulation results
function plotPressureFlow(simlog)

% Get simulation results
t = simlog.x4_Way_Directional_Valve_G.A.p.series.time;
p_A = simlog.x4_Way_Directional_Valve_G.A.p.series.values('MPa');
p_B = simlog.x4_Way_Directional_Valve_G.B.p.series.values('MPa');
p_P = simlog.x4_Way_Directional_Valve_G.P.p.series.values('MPa');
p_T = simlog.x4_Way_Directional_Valve_G.T.p.series.values('MPa');
mdot_PA = simlog.x4_Way_Directional_Valve_G.orifice_P_A.mdot_A.series.values('kg/s');
mdot_AT = simlog.x4_Way_Directional_Valve_G.orifice_A_T.mdot_A.series.values('kg/s');
mdot_PB = simlog.x4_Way_Directional_Valve_G.orifice_P_B.mdot_A.series.values('kg/s');
mdot_BT = simlog.x4_Way_Directional_Valve_G.orifice_B_T.mdot_A.series.values('kg/s');
opening_fraction = simlog.x4_Way_Directional_Valve_G.S.series.values;

% Plot results
handles(1) = subplot(3, 1, 1);
plot(t, opening_fraction, 'LineWidth', 1)
grid on
title('4-Way Directional Valve')
ylabel('Valve opening fraction')
hold off

handles(2) = subplot(3, 1, 2);
plot(t, p_A, 'LineWidth', 1)
hold on
plot(t, p_B, 'LineWidth', 1)
plot(t, p_P, 'LineWidth', 1)
plot(t, p_T, 'LineWidth', 1)
hold off
grid on
legend('p_A', 'p_B', 'p_P', 'p_T')
ylabel('Pressure (MPa)')

handles(2) = subplot(3, 1, 3);
plot(t, mdot_PA, 'LineWidth', 1)
hold on
plot(t, mdot_AT, 'LineWidth', 1)
plot(t, mdot_PB, 'LineWidth', 1)
plot(t, mdot_BT, 'LineWidth', 1)
hold off
grid on
legend('P-A', 'A-T', 'P-B', 'B-T')
ylabel('Mass flow rate (kg/s)')
xlabel('Time (s)')

linkaxes(handles, 'x')

end
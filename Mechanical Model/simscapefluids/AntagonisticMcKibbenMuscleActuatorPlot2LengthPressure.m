% Code to plot simulation results from AntagonisticMcKibbenMuscleActuator
%% Plot Description:
%
% The plot below shows the pressure and mass flow rates in air muscle 
% actuators.

% Copyright 2018 The MathWorks, Inc.

% Generate simulation results if they don't exist
if(~exist('simlog_AntagonisticMcKibbenMuscleActuator','var'))
    sim('AntagonisticMcKibbenMuscleActuator')
end

% Reuse figure if it exists, else create new figure
if ~exist('h2_AntagonisticMcKibbenMuscleActuator', 'var') || ...
        ~isgraphics(h2_AntagonisticMcKibbenMuscleActuator, 'figure')
    h2_AntagonisticMcKibbenMuscleActuator = figure('Name', 'AntagonisticMcKibbenMuscleActuator');
end
figure(h2_AntagonisticMcKibbenMuscleActuator)
clf(h2_AntagonisticMcKibbenMuscleActuator)

plotLengthPressure(simlog_AntagonisticMcKibbenMuscleActuator)

% Create plots from simulation results
function plotLengthPressure(simlog)

% Get simulation results
t = simlog.Air_Muscle_Actuator_Top.p_I.series.time;
p_air_muscle_top = simlog.Air_Muscle_Actuator_Top.p_I.series.values('MPa');
p_air_muscle_bottom = simlog.Air_Muscle_Actuator_Bottom.p_I.series.values('MPa');
length_muscle_top = simlog.Air_Muscle_Actuator_Top.actuator_length.series.values('cm');
length_muscle_bottom = simlog.Air_Muscle_Actuator_Bottom.actuator_length.series.values('cm');

% Plot results
simlog_handles(1) = subplot(2, 1, 1);
plot(t, p_air_muscle_top, 'LineWidth', 1)
hold on
plot(t, p_air_muscle_bottom, 'LineWidth', 1)
hold off
grid on
title('Air Muscle Actuators')
legend('Top', 'Bottom')
ylabel('Pressure (MPa)')

simlog_handles(2) = subplot(2, 1, 2);
plot(t, length_muscle_top, 'LineWidth', 1)
hold on
plot(t, length_muscle_bottom, 'LineWidth', 1)
hold off
grid on
legend('Top', 'Bottom')
ylabel('Actuator length (cm)')
xlabel('Time (s)')

linkaxes(simlog_handles, 'x')

end

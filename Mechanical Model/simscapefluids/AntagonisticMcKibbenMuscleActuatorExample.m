%% Antagonistic McKibben Muscle Actuator
%
% This demo shows a muscle actuation based on two air muscle actuators
% (or McKibben artificial muscles) in antagonistic connection. The air
% muscle actuators are connected to the opposite sides of a lever. The
% 4-way directional valve is controlled by an electro-mechanical valve
% actuator. In the 4-way directional way when the high-pressure path P-A
% and return line B-T are open, the top air muscle actuator contracts and
% forces the bottom air muscle actuator on the opposite side to extend.
% Similarly, as the high-pressure path P-B and return line A-T open, the
% bottom air muscle actuator starts to contract and forces the top air
% muscle actuator to extend. The oscillating motions of the muscles are
% converted into the angular rotation of the output load connected to the
% mechanical linkage modeled with the slider-cranks.
%
% Copyright 2018 The MathWorks, Inc.


%% Model

open_system('AntagonisticMcKibbenMuscleActuator')

set_param(find_system(bdroot,'FindAll','on','type','annotation','Tag','ModelFeatures'),'Interpreter','off');

%% Electro-Mechanical Valve Actuator Subsystem

open_system('AntagonisticMcKibbenMuscleActuator/Electro-Mechanical Valve Actuator','force')

%% Flow Control Valve Subsystems

open_system('AntagonisticMcKibbenMuscleActuator/Flow Control Valve Top','force')

%% Load Subsystem

open_system('AntagonisticMcKibbenMuscleActuator/Load','force')

%% Simulation Results from Scopes

set_param('AntagonisticMcKibbenMuscleActuator/Scope','open','on');
sim('AntagonisticMcKibbenMuscleActuator');

%%

set_param('AntagonisticMcKibbenMuscleActuator/Scope','open','off');

%% Simulation Results from Simscape Logging
%%
%
% The plots below show the pressures across and mass flow rates through the
% 4-Way Directional Valve (G) for a given voltage signal.
%

AntagonisticMcKibbenMuscleActuatorPlot1PressureFlow;

%%
%
% The plot below shows the pressure and mass flow rates in air muscle
% actuators.
%

AntagonisticMcKibbenMuscleActuatorPlot2LengthPressure;
%%


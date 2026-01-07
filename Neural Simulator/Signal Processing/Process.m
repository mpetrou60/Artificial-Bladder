%% Process Book Recordings
% B Metcalfe 2021

clearvars
close all

%% Load data
root_remote = 'C:\Users\mnp34\OneDrive - University of Bath\Documents\PhD\Year 2\Artificial Urinary Bladder Model\Neural Simulator\Simulated Data\';

fprintf("*** Loading data... ");

% find all csv files
d_temp = dir([root_remote, '\*.csv']);

% Get total number of files
p.nFiles = length(d_temp) / 4; % files = target_pressure, neurons_combined, neurons_individual and time

%% Settings
% ENG Downsample
p.n = 500e3/50e3;
% ENG pre-filter
p.lp = 0.001;
p.hp = 4.5;
% ENG & cysto Feature filter
p.flp = 0.05;
p.f = 1; % Flip to 1 to smooth
p.pnoise = [0.2 0.3]; % Pump noise band stop
% ENG ROW 
p.row = 988.7e-3; % 400e-3;
p.overlap = 0.356; % 0.067; % Percent 0.2;
p.fuse = 0; % Fuse pairs of windows (after Kia)

pow_corr = zeros(12,p.nFiles);
var_corr = zeros(12,p.nFiles);
mav_corr = zeros(12,p.nFiles);

%% Process all files in map
for id = 1:15 %p.nFiles

    fprintf("****** File %d of %d in map. ******\n", id, p.nFiles);

    fprintf("*** Parsing for TDMS and Cysto data files... \n");
    eng.file_name = "neurons_combined_" + id + ".csv";
    cysto.file_name = "target_pressure_" + id + ".csv";
    time_file_name = "time_" + id + ".csv";

    %% Load cysto recording 
    fprintf("*** Loading cysto... \n");
    cysto.Times = readmatrix(root_remote + time_file_name);
    cysto.p1 = readmatrix(root_remote + cysto.file_name);
    cysto.nt = length(cysto.Times);
    cysto.dt = cysto.Times(2) - cysto.Times(1);

    %% Load ENG (and downsample)
    fprintf("*** Loading ENG... \n");
    eng.d = readmatrix(root_remote + eng.file_name);
    eng.t = cysto.Times;
    eng.nu = length(eng.d(1,:));
    eng.dt = cysto.dt;
    eng.nt = length(eng.d);
    eng.t_old = eng.t;


    %% Remove artefacts (after Jezernik)
    for i = 1:eng.nu
        m = mean(eng.d(:, i));
        s = std(eng.d(:, i));
        % Threshold is the mean +/- 3.5 std's
        uT = m+(3.5*s); 
        lT = m-(3.5*s);
        % For all samples outside this, set to the mean
        eng.d(eng.d(:,i)>uT, i) = m;
        eng.d(eng.d(:,i)<lT, i) = m;
    end
    clear m s uT lT i
    
    figure()
    plot(eng.t, eng.d)

    %% Bandpass Filter ENG
%     disp('*** Filtering ENG...');
%     eng.d = bandpass(eng.d, [p.hp, p.lp], 1/eng.dt);
%     % For some reason the above is very slow..
% %     eng.d = freqfilt(eng.d, p.hp, p.lp, eng.dt);
% 
%     figure()
%     plot(eng.t, eng.d)
    
    %% Extract features
    disp('*** Extracting features...');
    % Convert window length from seconds to samples
    row = round(p.row/eng.dt);
    % Convert overlap from % to samples
    overlap = round(p.overlap*row);

    % Implement (TODO: nice seperate functions..)
    % Work out how many windows we will have
    % Effective window length...
    len = row - overlap;

    p.nwin = floor((eng.nt - overlap) / (len))-1;
    % Storage
    eng.power = zeros(p.nwin, eng.nu);
    eng.var = zeros(p.nwin, eng.nu);
    eng.mav = zeros(p.nwin, eng.nu);
    eng.wl = zeros(p.nwin, eng.nu);
    pwin = zeros(row+1, eng.nu);
    for i = 1:eng.nu
        for j = 1:p.nwin
            idx = j*len; % Starting position
            win = eng.d(idx:idx+row, i);
            % Fuse pairs of windows..
            if (p.fuse == 1)
                win = (win + pwin(:, i))./2;
                pwin(:, i) = eng.d(idx:idx+row, i);
            end

            % Extract features
            eng.pow(j, i) = rms(win)^2;
            eng.var(j, i) = var(win);
            eng.mav(j, i) = mad(win);
        end
    end
    clear len idx win i j pwin
    % Revise dt based on windowing
    eng.dt = eng.dt*(row - overlap);
    eng.nt = length(eng.pow);
    eng.t = [0:eng.nt-1]*eng.dt;
    fprintf('*** Window length: %d\n', row);
    fprintf('*** Number of windows: %d\n', p.nwin);
    fprintf('*** Feature sample rate: %d\n', 1/eng.dt);
    clear row overlap

    % Smooth features
    [b, a] = butter(2, p.flp*2*eng.dt, 'low');

    eng.pow = filtfilt(b, a, eng.pow);
    eng.var = filtfilt(b, a, eng.var);
    eng.mav = filtfilt(b, a, eng.mav);
    % Movmean smooth
    if (p.f == 1)
        for i = 1:eng.nu
            eng.pow(:, i) = smooth(eng.pow(:, i));
            eng.var(:, i) = smooth(eng.var(:, i));
            eng.mav(:, i) = smooth(eng.mav(:, i));
        end
    end
    
    %% Downsample pressure to match ENG (10 Hz)
    disp('*** Processing cysto...');
    % Pressure (started at 100 Hz or sometimes 50 Hz..for reasons)
    cysto.dt = cysto.Times(10)-cysto.Times(9);
    n = round((1/cysto.dt)/(1/eng.dt));
    n = round(eng.dt/cysto.dt);
    cysto.p1 = downsample(cysto.p1, n);
    cysto.nt = length(cysto.p1);
    cysto.dt = cysto.dt * n;
    cysto.t = [0:cysto.nt-1]*cysto.dt;
    clear n 

    %% Filter Cysto to remove pump noise
    % Remove negative pressures
    cysto.p1(cysto.p1<0) = 0;
    % Smooth features
    if (p.f == 1)
        cysto.p1 = lowpass(cysto.p1, p.flp, 1/cysto.dt);
    end
    % Remove pump artefact
    cysto.p1 = bandstop(cysto.p1, p.pnoise, 1/cysto.dt);

    %% Normalise ENG to initial value
    eng.pow = (eng.pow ./ eng.pow(1, :)) - 1;
    eng.var = (eng.var ./ eng.var(1, :)) - 1;
    eng.mav = (eng.mav ./ eng.mav(1, :)) - 1;

    %% Plot and save
    figure()
    title(eng.file_name)
    hold on
    subplot(3, 1, 1);
    hold on
    plot(eng.t_old, eng.d);
    xlabel('Time (Seconds)');
    ylabel('Raw ENG');
    subplot(3, 1, 2);
    hold on
    plot(eng.t, eng.mav);
    xlabel('Time (Seconds)');
    ylabel('Feature Extracted ENG');
    subplot(3, 1, 3);
    plot(cysto.t, cysto.p1);
    xlim([0 max(cysto.t)]);
    xlabel('Time (Seconds)')
    ylabel('Pressure (cmH_20)') 
    
    % save
    folder_dir = "C:\Users\mnp34\OneDrive - University of Bath\Documents\PhD\Year 2\Artificial Urinary Bladder Model\Neural Simulator\Signal Processing\Filtered Data\";
    name_csv_t = folder_dir + "MAV_" + string(id) + "_t.csv";
    name_csv_p = folder_dir + "MAV_" + string(id) + "_ps.csv";
    name_csv = folder_dir +  "MAV_" + string(id) + "_mav.csv";
%     writematrix(eng.mav, name_csv);
%     writematrix(eng.t, name_csv_t);
%     writematrix(cysto.p1, name_csv_p);

    % This needs MATLAB 2021
%     names = table2array(name);
%     name_string = string(names(1)) + " " + string(names(2));
%     exportgraphics(gcf,name_string+'.pdf','Append',true);
        
    %% Clean up
    clear name cysto rect eng

end
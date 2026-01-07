function [d] = freqfilt(d, fmin, fmax, dt)
%FREQFILT Frequency domain filtering

[nt, nu] = size(d);

f = (-nt/2:nt/2-1)/nt * (1/dt);
dft = fftshift(fft(d), 1);
% Filter in the freq domain with a tapered cosine window
dfiltft = zeros(size(dft));
I = find( f>fmin & f<fmax);
dfiltft(I,:) = dft(I,:) .* repmat(tukeywin(length(I),0.1),1,nu);
I = find( f<-fmin & f>-fmax);
dfiltft(I,:) = dft(I,:) .* repmat(tukeywin(length(I),0.1),1,nu);
dft = dfiltft;

% Convert back to the time domain
d = ifft(ifftshift(dft,1));
d = real(d);
end


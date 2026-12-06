
clc;
clear;
close all;

% ============================================================
% CONTROLADOR PI
% ============================================================

kp = 0.7;
ki = 1.32;

num = [kp, ki];
den = [1, 0];

C = tf(num, den);

% ============================================================
% DIAGRAMA DE BODE
% ============================================================

% Frequência em Hz
f = logspace(-2, 4, 1000);

% Conversão para rad/s
w = 2*pi*f;

figure;
bode(C, w);
grid on;

title('Diagrama de Bode - Controlador PI');

% ============================================================
% MARGENS DE ESTABILIDADE
% ============================================================

margin(C);
grid on;

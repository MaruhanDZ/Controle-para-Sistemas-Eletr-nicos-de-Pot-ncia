
% vetor com todas as possibilidades de combinações (mostrado apenas 1):
possiveisEscolhas = [0;
                     0;
                     1]
% vetor com a corrente medida das fases a,b,c
correnteMedida = [Ia;
                  Ib;
                  Ic]; %3x1
                
% matriz do modelo (corrente)
ModeloCorrente = [(1-R*Ts/L), 0, 0;
                   0, (1-R*Ts/L), 0;
                   0, 0, (1-R*Ts/L)]; %3x3
                    
% matriz do modelo (tensão)
ModeloTensao = [(Ts/L), 0, 0;
                 0, (Ts/L), 0;
                 0, 0, (Ts/L)]; %3x3
             
             
% matriz de constantes para obter a tensão aplicada
matrizConstantes = [2/3, -1/3, -1/3;
                    -1/3, 2/3, -1/3;
                    -1/3, -1/3, 2/3]; %3x3

% tensão predita (aplicada ao modelo) (vdc é medido) vdc = 1x1 (numero)          
tensaoPredita =   vdc * matrizConstantes * possiveisEscolhas %3x1

             
% predição do modelo em coordenadas abc
resposta = ModeloCorrente*correnteMedida + ModeloTensao*tensaoPredita %3x1

             
% Matriz de transformação abc -> dq
MtransformacaoDQ = [cos(theta), cos(theta - 2*pi/3), cos(theta - 4*pi/3);
     sin(theta), sin(theta - 2*pi/3), sin(theta - 4*pi/3)]; %3x2
 
 % resposta convertida para dq
 respostaDQ = MtransformacaoDQ*resposta % vetor 3x1 [id_pred; iq_pred; 0]
 
 
 
 
 
 



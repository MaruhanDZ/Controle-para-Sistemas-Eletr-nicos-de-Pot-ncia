// Parametros do sistema
double Ts = 1.0e-5; // tempo de execução
double L = 10.0e-3; // indutancia
double R = 0.01;    // resistencia
double C = 2.8e-3; // capacitancia
double iNom = 80;  // Corrente nominal (para normalização do erro)
double vdcNom = 400;   // Tensão nominal (para normalização do erro)

// Definições
double PI = 3.141592653589793;
double Idc = 25;    // corrente que chega ao capacitor


// pesos
double wId = 1.0;
double wIq = 1.0;
double wVdc = 100.0;


// Estados possiveis dos transistores S1, S2 e S3
const int sw[8][3] = {
    {0, 0, 0}, // s0
    {1, 0, 0}, // s1
    {1, 1, 0}, // s2
    {0, 1, 0}, // s3
    {0, 1, 1}, // s4
    {0, 0, 1}, // s5
    {1, 0, 1}, // s6
    {1, 1, 1}  // s7
};

// Parametros do modelo
double iconstant1 = (1.0 - R*Ts/L);
double iconstant2 = Ts/L;

// Corrente medida em abc
double correnteMedida[3][1] = {
    {Ia},
    {Ib},
    {Ic}
};

// Matrizes do modelo
double ModeloCorrente[3][3] = {
    {iconstant1, 0, 0},
    {0, iconstant1, 0},
    {0, 0, iconstant1}
};

double ModeloTensao[3][3] = {
    {iconstant2, 0, 0},
    {0, iconstant2, 0},
    {0, 0, iconstant2}
};

// Matriz de constantes
double matrizConstantes[3][3] = {
    { 2.0/3.0, -1.0/3.0, -1.0/3.0},
    {-1.0/3.0,  2.0/3.0, -1.0/3.0},
    {-1.0/3.0, -1.0/3.0,  2.0/3.0}
};

// Matriz de transformacao abc -> dq
// matriz alinhada em -pi/2
double MtransformacaoDQ[2][3] = {
    {
        cos(Theta - PI/2.0),
        cos(Theta - 2.0*PI/3.0 - PI/2.0),
        cos(Theta - 4.0*PI/3.0 - PI/2.0)
    },
    {
        sin(Theta - PI/2.0),
        sin(Theta - 2.0*PI/3.0 - PI/2.0),
        sin(Theta - 4.0*PI/3.0 - PI/2.0)
    }
};

// Variaveis auxiliares


double stateMatrix1[3][1];
double tensaoPredita[3][1];
double resposta[3][1];
double respostaDQ[2][1];

double correnteModelo[3][1];
double tensaoModelo[3][1];


int best = 0;
double g = 0;

double g_min = 1.0e30;
// Percorre os 8 estados possiveis
for (int i = 0; i < 8; i++) {

    // Matriz dos estados (3x1)
    for (int j = 0; j < 3; j++) {
        stateMatrix1[j][0] = (double)sw[i][j];
    }

    // Tensao predita:
    // tensaoPredita = vdc * matrizConstantes * stateMatrix1
    for (int j = 0; j < 3; j++) {

        tensaoPredita[j][0] = 0.0;

        for (int k = 0; k < 3; k++) {
            tensaoPredita[j][0] +=
                matrizConstantes[j][k] * stateMatrix1[k][0];
        }

        tensaoPredita[j][0] *= Vdc;
    }

    // Modelo da corrente:
    // correnteModelo = ModeloCorrente * correnteMedida
    for (int j = 0; j < 3; j++) {

        correnteModelo[j][0] = 0.0;

        for (int k = 0; k < 3; k++) {
            correnteModelo[j][0] +=
                ModeloCorrente[j][k] * correnteMedida[k][0];
        }
    }

    // Modelo da tensao:
    // tensaoModelo = ModeloTensao * tensaoPredita
    for (int j = 0; j < 3; j++) {

        tensaoModelo[j][0] = 0.0;

        for (int k = 0; k < 3; k++) {
            tensaoModelo[j][0] +=
                ModeloTensao[j][k] * tensaoPredita[k][0];
        }
    }

    // Resposta predita em abc:
    // resposta = correnteModelo + tensaoModelo
    for (int j = 0; j < 3; j++) {
        resposta[j][0] =
            correnteModelo[j][0] + tensaoModelo[j][0];
    }

    // Transformacao abc -> dq:
    // respostaDQ = MtransformacaoDQ * resposta

    for (int j = 0; j < 2; j++) {

        respostaDQ[j][0] = 0.0;

        for (int k = 0; k < 3; k++) {
            respostaDQ[j][0] +=
                MtransformacaoDQ[j][k] * resposta[k][0];
        }
    }

    // Neste ponto:
    double IdPred = (2.0 / 3.0) * respostaDQ[0][0];
    double IqPred = (2.0 / 3.0) * respostaDQ[1][0];
    
    double PoutPred = (3.0/2.0) * (IdPred * Vd + IqPred * Vq);
    PoutPred = sqrt(PoutPred * PoutPred);
    double Pin = Vdc*Idc;
    Pin = sqrt(Pin * Pin);
    double VdcPred = sqrt(Vdc*Vdc + 2.0 * (Ts/C) * (Pin - PoutPred));
    
    // Erros normalizados
    double eId = (refId - IdPred) / iNom;
    double eIq = (refIq - IqPred) / iNom;
    double eVdc = (refVdc - VdcPred) / vdcNom;
    
    // Funcao de custo quadratica
    g = wId * eId * eId
      + wIq * eIq * eIq
      + wVdc * eVdc * eVdc;
    
    // Seleciona o melhor estado
    if (g < g_min) {
        g_min = g;
        best = i;
        vdcPred = VdcPred;
    }

    // A funcao de custo do MPC sera implementada aqui.
}
// Estados de chaveamento selecionados
s1 = sw[best][0];
s2 = 1 - s1 ;
s3 = sw[best][1];
s4 = 1 - s3;
s5 = sw[best][2] ;
s6 = 1 - s5;
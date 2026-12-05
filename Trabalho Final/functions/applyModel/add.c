// Parametros do sistema
double Ts = 1e-5;
double L = 10e-3;
double R = 0.01;
double C = 2.8e-3;

double iNom = 80.0;
double vdcNom = 400.0;

double PI = 3.141592653589793;
double W = 376.9911184307752;

// Pesos da funcao custo
double wId = 1.0;
double wIq = 1.0;
double wVdc = 100.0;

// Estados de chaveamento
const int sw[8][3] = {
    {0,0,0},
    {1,0,0},
    {1,1,0},
    {0,1,0},
    {0,1,1},
    {0,0,1},
    {1,0,1},
    {1,1,1}
};

// Entradas do controlador
// Ia, Ib, Ic, Vdc, Theta, Vd, Vq
// refId, refIq, refVdc

// Matrizes do modelo
double A[3][3] = {
    {1-R*Ts/L, 0, 0},
    {0, 1-R*Ts/L, 0},
    {0, 0, 1-R*Ts/L}
};

double B[3][3] = {
    {Ts/L, 0, 0},
    {0, Ts/L, 0},
    {0, 0, Ts/L}
};

// Matriz de transformacao dos mosfets
double M[3][3] = {
    { 2.0/3.0, -1.0/3.0, -1.0/3.0},
    {-1.0/3.0,  2.0/3.0, -1.0/3.0},
    {-1.0/3.0, -1.0/3.0,  2.0/3.0}
};

// Vetores e matrizes auxiliares
double iabc[3][1];
double S[3][1];
double vabc[3][1];

double i1[3][1];
double i2[3][1];

double temp1[3][1];
double temp2[3][1];

double Mpark[2][3];
double iDQ[2][1];

double melhorCusto = 1e30;
int melhorEstado = 0;

double Vdc1, Vdc2;
double Pout1, Pout2;
double radicando;

double IdPred, IqPred;
double custo;

double theta2;
double fase[3] = {0.0, 2.0*PI/3.0, 4.0*PI/3.0};

int i, j, k;

// Correntes medidas
iabc[0][0] = Ia;
iabc[1][0] = Ib;
iabc[2][0] = Ic;

// Angulo no instante k+2
theta2 = Theta + 2.0*W*Ts;

// Matriz de transformacao abc -> dq
for (i = 0; i < 3; i++) {
    Mpark[0][i] = sin(theta2 - fase[i]);
    Mpark[1][i] = cos(theta2 - fase[i]);
}

// Avaliacao dos oito estados
for (k = 0; k < 8; k++) {

    // Vetor de chaveamento
    S[0][0] = sw[k][0];
    S[1][0] = sw[k][1];
    S[2][0] = sw[k][2];

    // Tensao do inversor em abc
    // vabc = Vdc * M * S
    for (i = 0; i < 3; i++) {
        vabc[i][0] = 0.0;

        for (j = 0; j < 3; j++) {
            vabc[i][0] += M[i][j] * S[j][0];
        }

        vabc[i][0] *= Vdc;
    }

    // Predicao da corrente em k+1
    // i1 = A*iabc + B*vabc
    for (i = 0; i < 3; i++) {
        temp1[i][0] = 0.0;
        temp2[i][0] = 0.0;

        for (j = 0; j < 3; j++) {
            temp1[i][0] += A[i][j] * iabc[j][0];
            temp2[i][0] += B[i][j] * vabc[j][0];
        }

        i1[i][0] = temp1[i][0] + temp2[i][0];
    }

    // Potencia de saida em k+1
    Pout1 = 0.0;

    for (i = 0; i < 3; i++) {
        Pout1 += vabc[i][0] * i1[i][0];
    }

    // Predicao da tensao do barramento CC em k+1
    radicando = Vdc*Vdc +
        (2.0*Ts/C)*(Vdc*Idc - Pout1);

    if (radicando < 0.0) radicando = 0.0;

    Vdc1 = sqrt(radicando);

    // Atualiza a tensao do inversor para k+2
    for (i = 0; i < 3; i++) {
        vabc[i][0] = 0.0;

        for (j = 0; j < 3; j++) {
            vabc[i][0] += M[i][j] * S[j][0];
        }

        vabc[i][0] *= Vdc1;
    }

    // Predicao da corrente em k+2
    // i2 = A*i1 + B*vabc
    for (i = 0; i < 3; i++) {
        temp1[i][0] = 0.0;
        temp2[i][0] = 0.0;

        for (j = 0; j < 3; j++) {
            temp1[i][0] += A[i][j] * i1[j][0];
            temp2[i][0] += B[i][j] * vabc[j][0];
        }

        i2[i][0] = temp1[i][0] + temp2[i][0];
    }

    // Potencia de saida em k+2
    Pout2 = 0.0;

    for (i = 0; i < 3; i++) {
        Pout2 += vabc[i][0] * i2[i][0];
    }

    // Predicao da tensao do barramento CC em k+2
    radicando = Vdc1*Vdc1 +
        (2.0*Ts/C)*(Vdc1*Idc - Pout2);

    if (radicando < 0.0) radicando = 0.0;

    Vdc2 = sqrt(radicando);

    // Transformacao abc -> dq somente em k+2
    // iDQ = (2/3) * Mpark * i2
    iDQ[0][0] = 0.0;
    iDQ[1][0] = 0.0;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            iDQ[i][0] += Mpark[i][j] * i2[j][0];
        }

        iDQ[i][0] *= 2.0/3.0;
    }

    IdPred = iDQ[0][0];
    IqPred = iDQ[1][0];

    // Funcao custo normalizada
    custo =
        wId * pow((refId - IdPred)/iNom, 2.0) +
        wIq * pow((refIq - IqPred)/iNom, 2.0) +
        wVdc * pow((refVdc - Vdc2)/vdcNom, 2.0);

    // Seleciona o melhor estado
    if (custo < melhorCusto) {
        melhorCusto = custo;
        melhorEstado = k;
    }
}

// Saidas de chaveamento
s1 = sw[melhorEstado][0];
s2 = 1 - s1;

s3 = sw[melhorEstado][1];
s4 = 1 - s3;

s5 = sw[melhorEstado][2];
s6 = 1 - s5;
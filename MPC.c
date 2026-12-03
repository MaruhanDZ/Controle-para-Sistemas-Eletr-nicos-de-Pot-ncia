
#include <math.h>

/* =====================================================
   PARAMETROS
   ===================================================== */

#define TS      1.0e-5
#define PI      3.14159265358979323846
#define SQRT3   1.7320508075688772
#define NP      2

#define F_GRID  60.0

/* SUBSTITUIR pelos parametros reais do circuito */
#define LF      10e-3
#define RF      0.01
#define CDC     2.0e-3

/* Corrente da fonte Is1 do barramento CC */
#define IS1     0.0

/* Pesos da funcao custo */
#define WD      1.0
#define WQ      1.0
#define WV      2.0
#define WSW     0.001

/* =====================================================
   MPC
   Entradas:
   Vdc, Vd, Vq, Id, Iq, refVdc, refId, refIq, Theta

   Saidas:
   S[0] = S1
   S[1] = S2
   S[2] = S3
   S[3] = S4
   S[4] = S5
   S[5] = S6
   ===================================================== */

void MPC_Controller(
    double Vdc,
    double Vd,
    double Vq,
    double Id,
    double Iq,
    double refVdc,
    double refId,
    double refIq,
    double Theta,
    double S[6])
{
    static int previous = 0;

    double Jmin = 1.0e30;
    int best = 0;

    const double omega = 2.0*PI*F_GRID;

    /* Normalizacao dos erros */
    const double Ibase = 50.0;
    const double Vbase = 400.0;

    /* ================================================
       AVALIACAO DAS 64 SEQUENCIAS
       ================================================ */

    for (int u1 = 0; u1 < 8; u1++)
    {
        for (int u2 = 0; u2 < 8; u2++)
        {
            double id = Id;
            double iq = Iq;
            double vdc = Vdc;

            double J = 0.0;

            int sequence[2] = {u1, u2};
            int old = previous;

            /* ========================================
               HORIZONTE DE PREDICAO NP = 2
               ======================================== */

            for (int k = 0; k < NP; k++)
            {
                int vector = sequence[k];

                /* Estados dos bracos */
                int Sa = (vector >> 2) & 1;
                int Sb = (vector >> 1) & 1;
                int Sc = vector & 1;

                /* Tensao do inversor em alpha-beta */
                double Valpha = (2.0/3.0)*vdc*
                    (Sa - 0.5*Sb - 0.5*Sc);

                double Vbeta = (vdc/SQRT3)*(Sb-Sc);

                /* Angulo previsto */
                double theta = Theta + omega*TS*(k+1);

                /* Tensao do inversor em dq */
                double Vdinv =
                    Valpha*cos(theta) + Vbeta*sin(theta);

                double Vqinv =
                    -Valpha*sin(theta) + Vbeta*cos(theta);

                /* ====================================
                   MODELO DISCRETO DO FILTRO RL
                   ==================================== */

                double did =
                    (Vdinv - Vd - RF*id)/LF + omega*iq;

                double diq =
                    (Vqinv - Vq - RF*iq)/LF - omega*id;

                id += TS*did;
                iq += TS*diq;

                /* ====================================
                   MODELO DO BARRAMENTO CC
                   ==================================== */

                double Pgrid = 1.5*(Vd*id + Vq*iq);

                double dvdc = (IS1 - Pgrid/vdc)/CDC;

                vdc += TS*dvdc;

                if (vdc < 50.0)
                    vdc = 50.0;

                /* ====================================
                   FUNCAO CUSTO
                   ==================================== */

                double ed = (refId-id)/Ibase;
                double eq = (refIq-iq)/Ibase;
                double ev = (refVdc-vdc)/Vbase;

                J += WD*ed*ed
                   + WQ*eq*eq
                   + WV*ev*ev;

                /* Penalizacao de chaveamento */
                int changes = 0;

                for (int b = 0; b < 3; b++)
                {
                    int x = (vector >> b) & 1;
                    int y = (old >> b) & 1;

                    if (x != y)
                        changes++;
                }

                J += WSW*changes;

                old = vector;
            }

            /* Melhor sequencia */
            if (J < Jmin)
            {
                Jmin = J;
                best = u1;
            }
        }
    }

    /* ================================================
       APLICACAO DO PRIMEIRO VETOR
       ================================================ */

    S[0] = (best >> 2) & 1;  // S1
    S[1] = !S[0];            // S2

    S[2] = (best >> 1) & 1;  // S3
    S[3] = !S[2];            // S4

    S[4] = best & 1;         // S5
    S[5] = !S[4];            // S6

    previous = best;
}

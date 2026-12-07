///
/// Ising Model cpp
///

#include "IsingModel.h"
#include <cmath>
#include <numeric>

IsingModel::IsingModel(int size, double temp) : L(size), T(temp), gen(std::random_device{}()), dis(0.0, 1.0), pos_dis(0, size -1)
{
    lattice.resize(L, std::vector<std::vector<int>>(L, std::vector<int>(L)));
    initializeLattice();
}

void IsingModel::initializeLattice()
{
    for (int i = 0; i < L; ++i)
        for (int j = 0; j < L; ++j)
            for (int k = 0; k < L; ++k)
                lattice[i][j][k] = 1;
}

void IsingModel::randomizeLattice()
{
    for (int i = 0; i < L; ++i)
        for (int j = 0; j < L; ++j)
            for (int k = 0; k < L; ++k)
                lattice[i][j][k] = (dis(gen) < 0.5) ? 1 : -1;
}

double IsingModel::calculateDeltaE(int x, int y, int z)
{
    int left   = lattice[(x - 1 + L) % L][y][z];
    int right  = lattice[(x + 1) % L][y][z];
    int down   = lattice[x][(y - 1 + L) % L][z];
    int up     = lattice[x][(y + 1) % L][z];

    int neighbors_sum = left + right + down + up;

    return 2.0 * lattice[x][y][z] * neighbors_sum;
}

void IsingModel::sweep()
{
    for (int n = 0; n < L * L * L; ++n)
    {
        int x = pos_dis(gen);
        int y = pos_dis(gen);
        int z = pos_dis(gen);

        double deltaE = calculateDeltaE(x, y, z);

        if (deltaE <= 0)
        {
            lattice[x][y][z] *= -1;
        }
        else if (dis(gen) < std::exp(-deltaE / T))
        {
            lattice[x][y][z] *= -1;
        }
    }
}

double IsingModel::getMagnetization()
{
    double sum = 0;
    for (int x = 0; x < L; ++x) {
        for (int y = 0; y < L; ++y) {
            for (int z = 0; z < L; ++z) {
                sum += lattice[x][y][z];
            }
        }
    }
    return std::abs(sum) / (L * L * L);
}
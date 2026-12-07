///
/// IsingModel header
///

#ifndef PROJECT_7_ISINGMODEL_H
#define PROJECT_7_ISINGMODEL_H

#include <vector>
#include <random>

class IsingModel
{
private:
    int L; // The lattice dimension
    double T; // Temperature
    std::vector<std::vector<std::vector<int>>> lattice;

    // Generate the random numbers
    std::mt19937 gen;
    std::uniform_real_distribution<double> dis;
    std::uniform_int_distribution<int> pos_dis;

public:
    IsingModel(int size, double temp);

    // Monte Carlo brains
    double calculateDeltaE(int x, int y, int z);
    void sweep();

    // Metrics
    double getMagnetization();
    void setTemperature(double newT) { T = newT; }
    void initializeLattice();      // all spins up (ordered start)
    void randomizeLattice();       // random spins (hot start)

    // Read-only access for visualization
    int getSize() const { return L; }
    int getSpin(int x, int y, int z) const { return lattice[x][y][z]; }
};

#endif //PROJECT_7_ISINGMODEL_H
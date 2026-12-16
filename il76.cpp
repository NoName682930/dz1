#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

namespace Phys {
const double PI    = 3.14159265358979323846;
const double G0    = 9.80665;
const double KGF   = 9.80665;
const double R_AIR = 287.05287;
const double GAMMA = 1.4;
const double R_EARTH = 6356767.0;

inline double deg2rad(double d) { return d * PI / 180.0; }
inline double rad2deg(double r) { return r * 180.0 / PI; }
inline double kmh(double ms) { return ms * 3.6; }
}

class Table1D {
    vector<double> x_, y_;

public:
    Table1D() {}
    Table1D(const vector<double>& x, const vector<double>& y) : x_(x), y_(y) {
        if (x_.size() != y_.size() || x_.size() < 2)
            throw runtime_error("Table1D: неверные размеры таблицы");
        for (size_t k = 1; k < x_.size(); ++k)
            if (x_[k] <= x_[k - 1]) throw runtime_error("Table1D: x должен возрастать");
    }

    double operator()(double v) const {
        if (v <= x_.front()) return y_.front();
        if (v >= x_.back()) return y_.back();
        size_t k = upper_bound(x_.begin(), x_.end(), v) - x_.begin();
        double t = (v - x_[k - 1]) / (x_[k] - x_[k - 1]);
        return y_[k - 1] + t * (y_[k] - y_[k - 1]);
    }

    double extrapolate(double v) const {
        size_t n = x_.size();
        if (v < x_.front()) {
            double s = (y_[1] - y_[0]) / (x_[1] - x_[0]);
            return y_[0] + s * (v - x_[0]);
        }
        if (v > x_.back()) {
            double s = (y_[n - 1] - y_[n - 2]) / (x_[n - 1] - x_[n - 2]);
            return y_[n - 1] + s * (v - x_[n - 1]);
        }
        return (*this)(v);
    }

    Table1D inverse() const { return Table1D(y_, x_); }

    double xMin() const { return x_.front(); }
    double xMax() const { return x_.back(); }
};

class Environment {
    static double geopotential(double H) {
        return Phys::R_EARTH * H / (Phys::R_EARTH + H);
    }

public:
    double getTemperature(double H) const {
        double h = geopotential(max(0.0, H));
        return h <= 11000.0 ? 288.15 - 0.0065 * h : 216.65;
    }
    double getAtmosphericPressure(double H) const {
        double h = geopotential(max(0.0, H));
        if (h <= 11000.0) return 101325.0 * pow(1.0 - 0.0065 * h / 288.15, 5.255877);
        return 22632.0 * exp(-(h - 11000.0) * Phys::G0 / (Phys::R_AIR * 216.65));
    }
    double getDensity(double H) const {
        return getAtmosphericPressure(H) / (Phys::R_AIR * getTemperature(H));
    }
    double getSoundSpeed(double H) const {
        return sqrt(Phys::GAMMA * Phys::R_AIR * getTemperature(H));
    }
};

class Engine {
    Table1D cp0_, cp35_, cp55_, cp80_;
    Table1D cpThrottle_;

public:
    Engine() {
        cp0_  = Table1D({0, 8, 11}, {0.475, 0.411, 0.388});
        cp35_ = Table1D({0, 4, 8, 11}, {0.670, 0.600, 0.580, 0.575});
        cp55_ = Table1D({0, 4, 8, 10.7}, {0.770, 0.710, 0.660, 0.640});
        cp80_ = Table1D({0, 4, 8, 11}, {0.880, 0.830, 0.750, 0.700});

        cpThrottle_ = Table1D({0.42, 0.60, 0.70, 0.90, 1.00, 1.12},
                              {1.080, 1.014, 1.000, 0.993, 1.000, 1.036});
    }

    double thrustNominalKgf(double H, double M) const {
        double h = H / 1000.0;
        double p0  = 9500.0 - 509.0 * h;
        double p35 = (h <= 8.0) ? 7350.0 - 394.0 * h : 4200.0 - 300.0 * (h - 8.0);
        double p55 = (h <= 8.0) ? 6500.0 - 325.0 * h : 3900.0 - 260.0 * (h - 8.0);
        double p80 = (h <= 8.0) ? 5900.0 - 250.0 * h : 3900.0 - 400.0 * (h - 8.0);
        return interpolateByMach(M, p0, p35, p55, p80);
    }

    double cpNominal(double H, double M) const {
        double h = H / 1000.0;
        return interpolateByMach(M, cp0_(h), cp35_(h), cp55_(h), cp80_(h));
    }

    double specificFuel(double H, double M, double nu) const {
        return cpNominal(H, M) * cpThrottle_(nu);
    }

private:
    static double interpolateByMach(double M, double v0, double v35, double v55, double v80) {
        M = max(0.0, M);
        if (M <= 0.35) return v0 + (v35 - v0) * M / 0.35;
        if (M <= 0.55) return v35 + (v55 - v35) * (M - 0.35) / 0.20;

        return v55 + (v80 - v55) * (M - 0.55) / 0.25;
    }
};

class Aerodynamics {
    Table1D cyOfAlpha_;
    Table1D alphaOfCy_;
    Table1D cxOfCy_;
    Table1D cyMax_, cyDop_;
    double sweepCos_;
    double machRef_;

    double compress(double M) const {
        double a = machRef_ * sweepCos_, b = min(M, 0.90) * sweepCos_;
        return sqrt(1.0 - a * a) / sqrt(1.0 - b * b);
    }

public:
    double deltaCxRough;

    Aerodynamics() {
        cyOfAlpha_ = Table1D({-5.0, 0.6, 4.4, 7.5, 8.8, 10.6, 12.5, 14.0, 15.3, 16.8, 20.0},
                             {-0.45, 0.0, 0.30, 0.55, 0.70, 0.85, 1.00, 1.10, 1.20, 1.30, 1.40});
        alphaOfCy_ = cyOfAlpha_.inverse();

        cxOfCy_ = Table1D({0.0, 0.2, 0.4, 0.6, 0.77, 0.96, 1.05, 1.15, 1.25, 1.40},
                          {0.0190, 0.0246, 0.0327, 0.0405, 0.0540, 0.0680, 0.0800, 0.0920, 0.1140, 0.1500});
        deltaCxRough = 0.0;
        cyMax_ = Table1D({0.32, 0.40, 0.50, 0.60, 0.70, 0.80}, {1.447, 1.400, 1.340, 1.174, 1.016, 0.800});
        cyDop_ = Table1D({0.33, 0.40, 0.50, 0.60, 0.70, 0.80}, {1.240, 1.200, 1.160, 1.060, 0.920, 0.720});
        sweepCos_ = cos(Phys::deg2rad(35.0));
        machRef_ = 0.25;
    }

    double cyMax(double M) const { return cyMax_(M); }
    double cyDop(double M) const { return cyDop_(M); }

    double cy(double alphaRad, double M) const {
        return compress(M) * cyOfAlpha_.extrapolate(Phys::rad2deg(alphaRad));
    }

    double alphaFor(double Cy, double M) const {
        return Phys::deg2rad(alphaOfCy_.extrapolate(Cy / compress(M)));
    }

    double cx(double Cy, double M) const {
        double c = cxOfCy_(fabs(Cy)) + deltaCxRough;
        double Mcr = 0.77 - 0.10 * fabs(Cy);
        if (M > Mcr) c += 20.0 * pow(M - Mcr, 3.0);
        return c;
    }
};

class FlightEnvelope {
    Table1D vMinOfH_, vMaxOfH_;

public:
    FlightEnvelope() {
        vMinOfH_ = Table1D({0, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000, 10800, 11000},
                           {283, 292, 303, 317, 337, 359, 385, 426, 469, 519, 581, 637, 655});
        vMaxOfH_ = Table1D({0, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 7500, 9000, 10000, 11000},
                           {600, 650, 700, 730, 752, 778, 805, 840, 866, 845, 834, 822});
    }
    double vMinKmh(double H) const { return vMinOfH_(H); }
    double vMaxKmh(double H) const { return vMaxOfH_(H); }
    bool inside(double V_ms, double H) const {
        double v = Phys::kmh(V_ms);
        return v >= vMinKmh(H) - 1.0 && v <= vMaxKmh(H) + 1.0;
    }
};

struct SegmentResult {
    bool ok = false;
    double dt = 0;
    double dFuel = 0;
    double dL = 0;
    double alpha = 0;
    double theta = 0;
    double Cy = 0;
    double mach = 0;
    double thrustKgf = 0;
    double nu = 0;
};

class Aircraft {
public:
    string name;
    double mass0;
    double wingArea;
    int nEngines;
    double phiP;
    Environment env;
    Engine engine;
    Aerodynamics aero;
    FlightEnvelope envelope;
    int subSteps;

    Aircraft(const string& n, double m0, double S, int ne, double phi = 0.0)
        : name(n), mass0(m0), wingArea(S), nEngines(ne), phiP(phi), subSteps(6) {}

    bool computeForces(char type, double K, double V, double H, double m, double P,
                       double& alphaOut, double& thetaOut, double& CyOut, double& dVdtOut,
                       double& machOut) const {
        const double M  = V / env.getSoundSpeed(H);
        const double qS = 0.5 * env.getDensity(H) * V * V * wingArea;
        double alpha = aero.alphaFor(m * Phys::G0 / qS, M);
        double theta = 0.0, Cy = 0.0, X = 0.0;

        for (int it = 0; it < 80; ++it) {
            double gam = alpha + phiP;
            Cy = (m * Phys::G0 * cos(theta) - P * sin(gam)) / qS;
            double alphaNew = aero.alphaFor(Cy, M);
            X = aero.cx(Cy, M) * qS;
            double thetaNew = 0.0;
            if (type != 'A') {
                double den = m * (Phys::G0 + (type == 'C' ? V / K : 0.0));
                double sinT = (P * cos(gam) - X) / den;
                if (sinT <= 0.0) return false;
                thetaNew = asin(min(sinT, 0.7));
            }
            double err = fabs(alphaNew - alpha) + fabs(thetaNew - theta);
            alpha = 0.5 * (alpha + alphaNew);
            theta = 0.5 * (theta + thetaNew);
            if (err < 1e-9) break;
        }

        double gam = alpha + phiP;
        Cy = (m * Phys::G0 * cos(theta) - P * sin(gam)) / qS;
        X  = aero.cx(Cy, M) * qS;
        if (Cy > aero.cyDop(M)) return false;
        double dVdt;
        if (type == 'A')      dVdt = (P * cos(gam) - X) / m;
        else if (type == 'B') dVdt = 0.0;
        else                  dVdt = V * sin(theta) / K;
        if (type == 'A' && dVdt <= 1e-4) return false;

        alphaOut = alpha; thetaOut = theta; CyOut = Cy; dVdtOut = dVdt; machOut = M;
        return true;
    }

    double consumeFuel(double thrustKgf, double cp, double dt) const {
        return thrustKgf * cp / 3600.0 * dt;
    }

    SegmentResult flySegment(char type, double V1, double H1, double V2, double H2,
                             double m0, double nu) const {
        SegmentResult r;
        const double dV = V2 - V1, dH = H2 - H1;
        const double K = (type == 'C') ? dH / dV : 0.0;
        const int N = subSteps;
        double m = m0, tSum = 0, fSum = 0, lSum = 0;
        double aSum = 0, thSum = 0, cySum = 0, mSum = 0, pSum = 0;

        for (int k = 0; k < N; ++k) {
            double s = (k + 0.5) / N;
            double V = V1 + s * dV, H = H1 + s * dH;
            double M = V / env.getSoundSpeed(H);
            double thrKgf = nEngines * engine.thrustNominalKgf(H, M) * nu;
            double cp = engine.specificFuel(H, M, nu);
            double alpha, theta, Cy, dVdt, mach;
            if (!computeForces(type, K, V, H, m, thrKgf * Phys::KGF, alpha, theta, Cy, dVdt, mach))
                return r;
            double dt;
            if (type == 'A') dt = (dV / N) / dVdt;
            else             dt = (dH / N) / (V * sin(theta));
            double dm = consumeFuel(thrKgf, cp, dt);
            m -= dm;
            tSum += dt; fSum += dm; lSum += V * cos(theta) * dt;
            aSum += alpha * dt; thSum += theta * dt; cySum += Cy * dt; mSum += mach * dt;
            pSum += thrKgf * dt;
        }
        r.ok = true; r.dt = tSum; r.dFuel = fSum; r.dL = lSum;
        r.alpha = aSum / tSum; r.theta = thSum / tSum; r.Cy = cySum / tSum;
        r.mach = mSum / tSum; r.thrustKgf = pSum / tSum; r.nu = nu;
        return r;
    }
};

struct TrajectoryPoint {
    int i = 0, j = 0;
    double V = 0, H = 0;
    bool reached = false;
    double J = numeric_limits<double>::infinity();
    double t = 0, fuel = 0, L = 0, mass = 0;
    double alpha = 0, theta = 0, Cy = 0, mach = 0;
    double nu = 0, thrustKgf = 0;
    char seg = '-';
    int pi = -1, pj = -1;
};

class Trajectory {
public:
    vector<TrajectoryPoint> points;
    string title;

    void addPoint(const TrajectoryPoint& p) { points.push_back(p); }
    double totalTime() const { return points.empty() ? 0 : points.back().t; }
    double totalFuel() const { return points.empty() ? 0 : points.back().fuel; }
    double totalRange() const { return points.empty() ? 0 : points.back().L; }

    void print(ostream& os) const {
        os << "\n" << title << "\n";
        os << " N | уч |  V,км/ч |   H,м |    M | alpha,° | theta,° |   Cy | режим |  Pсум,кгс |"
              "   t,с |  L,км | топл,кг\n";
        os << string(121, '-') << "\n";
        for (size_t k = 0; k < points.size(); ++k) {
            const TrajectoryPoint& p = points[k];
            os << setw(2) << k << " |  " << p.seg << " | " << fixed << setprecision(1)
               << setw(7) << Phys::kmh(p.V) << " | " << setw(6) << p.H << " | "
               << setprecision(3) << setw(4) << p.mach << " | " << setprecision(2)
               << setw(7) << Phys::rad2deg(p.alpha) << " | " << setw(7) << Phys::rad2deg(p.theta)
               << " | " << setw(4) << p.Cy << " | " << setw(5) << setprecision(2) << p.nu
               << " | " << setw(9) << setprecision(0) << p.thrustKgf << " | " << setw(5)
               << setprecision(1) << p.t << " | " << setw(5) << setprecision(2) << p.L / 1000.0
               << " | " << setw(7) << setprecision(1) << p.fuel << "\n";
        }
    }

    void saveToCSV(const string& filename) const {
        ofstream f(filename);
        if (!f) throw runtime_error("Не удалось открыть файл " + filename);
        f << "node,segment,V_kmh,H_m,L_km,t_s,fuel_kg,mass_kg,alpha_deg,theta_deg,Cy,Mach,"
             "throttle,thrust_kgf\n";
        for (size_t k = 0; k < points.size(); ++k) {
            const TrajectoryPoint& p = points[k];
            f << k << "," << p.seg << "," << setprecision(7) << Phys::kmh(p.V) << "," << p.H << ","
              << p.L / 1000.0 << "," << p.t << "," << p.fuel << "," << p.mass << ","
              << Phys::rad2deg(p.alpha) << "," << Phys::rad2deg(p.theta) << "," << p.Cy << ","
              << p.mach << "," << p.nu << "," << p.thrustKgf << "\n";
        }
        cout << "Траектория сохранена: " << filename << "\n";
    }
};

enum class Criterion { MIN_FUEL, MIN_TIME, MIXED };

class DynamicProgrammingSolver {
    const Aircraft& ac;
    Criterion crit;
    double lambda;
    int nV, nH;
    double V0, H0, dV, dH;
    vector<double> throttleLevels;
    vector<vector<TrajectoryPoint>> grid;

    double weight(const SegmentResult& r) const {
        switch (crit) {
            case Criterion::MIN_FUEL: return r.dFuel;
            case Criterion::MIN_TIME: return r.dt;
            default: return lambda * r.dFuel + (1.0 - lambda) * r.dt;
        }
    }

public:
    DynamicProgrammingSolver(const Aircraft& a, Criterion c, double lam, int nv, int nh,
                             double Vstart, double Hstart, double Vend, double Hend,
                             double thrustCap)
        : ac(a), crit(c), lambda(lam), nV(nv), nH(nh), V0(Vstart), H0(Hstart) {
        dV = (Vend - Vstart) / nV;
        dH = (Hend - Hstart) / nH;

        for (double nu : {0.42, 0.60, 0.70, 0.80, 0.90, 1.00})
            if (nu <= thrustCap + 1e-9) throttleLevels.push_back(nu);
        if (thrustCap > 1.0 + 1e-9) throttleLevels.push_back(thrustCap);
        grid.assign(nV + 1, vector<TrajectoryPoint>(nH + 1));
    }

    double stepV() const { return dV; }
    double stepH() const { return dH; }

    void computeOptimalTrajectory() {
        static const int di[3] = {1, 0, 1};
        static const int dj[3] = {0, 1, 1};
        static const char type[3] = {'A', 'B', 'C'};

        for (int i = 0; i <= nV; ++i) {
            for (int j = 0; j <= nH; ++j) {
                TrajectoryPoint& n = grid[i][j];
                n.i = i; n.j = j;
                n.V = V0 + i * dV;
                n.H = H0 + j * dH;
                if (!ac.envelope.inside(n.V, n.H)) continue;

                if (i == 0 && j == 0) {
                    n.reached = true; n.J = 0.0; n.mass = ac.mass0;
                    continue;
                }
                for (int c = 0; c < 3; ++c) {
                    int pi = i - di[c], pj = j - dj[c];
                    if (pi < 0 || pj < 0) continue;
                    const TrajectoryPoint& p = grid[pi][pj];
                    if (!p.reached) continue;
                    for (double nu : throttleLevels) {
                        SegmentResult r = ac.flySegment(type[c], p.V, p.H, n.V, n.H, p.mass, nu);
                        if (!r.ok) continue;
                        double Jc = p.J + weight(r);
                        if (Jc < n.J) {
                            n.reached = true; n.J = Jc;
                            n.t = p.t + r.dt; n.fuel = p.fuel + r.dFuel; n.L = p.L + r.dL;
                            n.mass = p.mass - r.dFuel;
                            n.alpha = r.alpha; n.theta = r.theta; n.Cy = r.Cy; n.mach = r.mach;
                            n.nu = r.nu; n.thrustKgf = r.thrustKgf; n.seg = type[c];
                            n.pi = pi; n.pj = pj;
                        }
                    }
                }
            }
        }
    }

    const vector<vector<TrajectoryPoint>>& gridRef() const { return grid; }
    bool finalReached() const { return grid[nV][nH].reached; }

    int reachedNodes() const {
        int cnt = 0;
        for (const auto& col : grid) for (const auto& p : col) cnt += p.reached ? 1 : 0;
        return cnt;
    }

    Trajectory traceBack(const string& title) const {
        Trajectory tr;
        tr.title = title;
        int i = nV, j = nH;
        while (i >= 0 && j >= 0) {
            const TrajectoryPoint& p = grid[i][j];
            tr.addPoint(p);
            if (p.pi < 0) break;
            int ni = p.pi, nj = p.pj;
            i = ni; j = nj;
        }
        reverse(tr.points.begin(), tr.points.end());

        if (tr.points.size() > 1) {
            TrajectoryPoint& s = tr.points[0];
            const TrajectoryPoint& f = tr.points[1];
            s.alpha = f.alpha; s.theta = f.theta; s.Cy = f.Cy; s.mach = f.mach;
            s.nu = f.nu; s.thrustKgf = f.thrustKgf; s.seg = f.seg;
        }
        return tr;
    }
};

void writeTrajectoryBlock(ofstream& f, const string& name, const Trajectory& tr) {
    f << "$" << name << " << EOD\n";
    for (const TrajectoryPoint& p : tr.points)
        f << Phys::kmh(p.V) << " " << p.H << " " << p.L / 1000.0 << " "
          << Phys::rad2deg(p.alpha) << " " << p.fuel << "\n";
    f << "EOD\n";
}

bool plotWithGnuplot(const Aircraft& ac, const Trajectory& fuel, const Trajectory& time,
                     const string& script, const string& png) {
    ofstream f(script);
    if (!f) return false;
    f << fixed << setprecision(4);
    writeTrajectoryBlock(f, "fuel", fuel);
    writeTrajectoryBlock(f, "time", time);
    f << "$vmin << EOD\n";
    for (double H = 0; H <= 6500.0 + 1e-9; H += 100.0) f << ac.envelope.vMinKmh(H) << " " << H << "\n";
    f << "EOD\n$vmax << EOD\n";
    for (double H = 0; H <= 6500.0 + 1e-9; H += 100.0) f << ac.envelope.vMaxKmh(H) << " " << H << "\n";
    f << "EOD\n";
    f << "set encoding utf8\n"
         "set terminal pngcairo size 1500,1000 enhanced font 'Arial,11'\n"
         "set output '" << png << "'\n"
         "set grid\n"
         "set key left top\n"
         "set multiplot layout 2,2 title 'Ил-76, вариант 4: оптимальная траектория (динамическое программирование)'\n"
         "set title 'Траектория в плоскости V-H'\n"
         "set xlabel 'V, км/ч'; set ylabel 'H, м'\n"
         "set xrange [250:850]; set yrange [0:6500]\n"
         "plot $vmin using 1:2 with lines lw 2 lc rgb '#888888' title 'граница области полёта', "
         "$vmax using 1:2 with lines lw 2 lc rgb '#888888' notitle, "
         "$fuel using 1:2 with linespoints lw 2 pt 7 ps 0.6 lc rgb '#d62728' title 'минимум топлива', "
         "$time using 1:2 with linespoints lw 2 pt 5 ps 0.6 lc rgb '#1f77b4' title 'минимум времени'\n"
         "set autoscale x; set autoscale y\n"
         "set title 'Угол атаки по дальности'\n"
         "set xlabel 'L, км'; set ylabel 'alpha, град'\n"
         "plot $fuel using 3:4 with linespoints lw 2 pt 7 ps 0.6 lc rgb '#d62728' title 'минимум топлива', "
         "$time using 3:4 with linespoints lw 2 pt 5 ps 0.6 lc rgb '#1f77b4' title 'минимум времени'\n"
         "set title 'Высота полёта по дальности'\n"
         "set xlabel 'L, км'; set ylabel 'H, м'\n"
         "plot $fuel using 3:2 with linespoints lw 2 pt 7 ps 0.6 lc rgb '#d62728' title 'минимум топлива', "
         "$time using 3:2 with linespoints lw 2 pt 5 ps 0.6 lc rgb '#1f77b4' title 'минимум времени'\n"
         "set title 'Расход топлива по дальности'\n"
         "set xlabel 'L, км'; set ylabel 'Gт, кг'\n"
         "plot $fuel using 3:5 with linespoints lw 2 pt 7 ps 0.6 lc rgb '#d62728' title 'минимум топлива', "
         "$time using 3:5 with linespoints lw 2 pt 5 ps 0.6 lc rgb '#1f77b4' title 'минимум времени'\n"
         "unset multiplot\n"
         "unset output\n";
    f.close();
    cout << flush;
    return system(("gnuplot " + script).c_str()) == 0;
}

void printModelCheck(const Aircraft& ac) {
    cout << "\n=== Проверка аппроксимаций ===\n" << fixed;
    cout << "Атмосфера (ГОСТ 4401-81):  H, м | T, K | p, Па | rho, кг/м3 | a, м/с\n";
    for (double H : {0.0, 300.0, 2000.0, 5000.0, 6000.0}) {
        cout << setw(26) << setprecision(0) << H << " | " << setprecision(2) << setw(6)
             << ac.env.getTemperature(H) << " | " << setprecision(0) << setw(7)
             << ac.env.getAtmosphericPressure(H) << " | " << setprecision(4) << setw(7)
             << ac.env.getDensity(H) << " | " << setprecision(2) << ac.env.getSoundSpeed(H) << "\n";
    }
    cout << "Двигатель Д-30КП (номинал, на один двигатель):  H, м | M | P, кгс | Cp, кг/(кгс*ч)\n";
    for (double H : {0.0, 2000.0, 5000.0, 11000.0}) {
        for (double M : {0.0, 0.35, 0.55, 0.80}) {
            if (H == 11000.0 && M != 0.80) continue;
            cout << setw(40) << setprecision(0) << H << " | " << setprecision(2) << M << " | "
                 << setprecision(0) << setw(5) << ac.engine.thrustNominalKgf(H, M) << " | "
                 << setprecision(3) << ac.engine.cpNominal(H, M) << "\n";
        }
    }
    cout << "(контроль по таблицам: земля, V=0: 9500 кгс, 0.475; H=11 км, M=0.8: 2920 кгс, 0.690)\n";
    cout << "Аэродинамика:  M | Cy доп | Cy max | alpha(Cy=0.5),° | Cx(Cy=0.5)\n";
    for (double M : {0.25, 0.40, 0.60, 0.70})
        cout << setw(14) << setprecision(2) << M << " | " << setw(6) << ac.aero.cyDop(M) << " | "
             << setw(6) << ac.aero.cyMax(M) << " | " << setw(15)
             << Phys::rad2deg(ac.aero.alphaFor(0.5, M)) << " | " << setprecision(4)
             << ac.aero.cx(0.5, M) << "\n";
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {

        const double MASS0 = 155000.0;
        const double WING_AREA = 300.0;
        const int N_ENGINES = 4;
        const double H_START = 300.0, V_START = 300.0 / 3.6;
        const double H_END = 5000.0,  V_END = 750.0 / 3.6;
        const double THRUST_CAP = 1.00;

        int nV = 25, nH = 20;
        if (argc >= 3) { nV = atoi(argv[1]); nH = atoi(argv[2]); }
        if (nV < 1 || nH < 1) throw runtime_error("nV и nH должны быть положительными");

        Aircraft il76("Ил-76", MASS0, WING_AREA, N_ENGINES);

        cout << "Самолёт Ил-76, вариант 4: H " << H_START << " -> " << H_END << " м, V "
             << Phys::kmh(V_START) << " -> " << Phys::kmh(V_END) << " км/ч, тяга <= "
             << THRUST_CAP * 100 << " % номинала\n";
        cout << "Сетка: " << nV << " x " << nH << " шагов, dV = " << (V_END - V_START) / nV
             << " м/с, dH = " << (H_END - H_START) / nH << " м\n";

        printModelCheck(il76);

        struct Run { Criterion c; string label, csv; };
        vector<Run> runs = {{Criterion::MIN_FUEL, "Минимум расхода топлива", "traj_minFuel.csv"},
                            {Criterion::MIN_TIME, "Минимум времени полёта", "traj_minTime.csv"}};

        vector<Trajectory> results;
        for (const Run& run : runs) {
            DynamicProgrammingSolver solver(il76, run.c, 0.5, nV, nH, V_START, H_START, V_END,
                                            H_END, THRUST_CAP);
            solver.computeOptimalTrajectory();
            if (!solver.finalReached()) {
                cerr << "Конечная точка недостижима. Достижимых узлов: " << solver.reachedNodes()
                     << ". Проверьте ограничения (область полёта, Cy доп, тяга).\n";
                return 2;
            }
            Trajectory tr = solver.traceBack("=== " + run.label + " ===");
            tr.print(cout);
            tr.saveToCSV(run.csv);
            results.push_back(tr);
        }

        cout << "\n=== Итог ===\n";
        cout << "Критерий               | время, с | время, мин | топливо, кг | дальность, км | масса в конце, кг\n";
        for (size_t k = 0; k < runs.size(); ++k) {
            cout << left << setw(22) << runs[k].label << " | " << right << fixed << setw(8)
                 << setprecision(1) << results[k].totalTime() << " | " << setw(10) << setprecision(2)
                 << results[k].totalTime() / 60.0 << " | " << setw(11) << setprecision(1)
                 << results[k].totalFuel() << " | " << setw(13) << setprecision(2)
                 << results[k].totalRange() / 1000.0 << " | " << setw(10) << setprecision(0)
                 << results[k].points.back().mass << "\n";
        }

        if (plotWithGnuplot(il76, results[0], results[1], "plot_results.plt", "il76_results.png"))
            cout << "\nГрафики построены: il76_results.png\n";
        else
            cout << "\ngnuplot не найден или завершился с ошибкой. Скрипт plot_results.plt создан, "
                    "запустите вручную: gnuplot plot_results.plt\n";
    } catch (const exception& e) {
        cerr << "ОШИБКА: " << e.what() << endl;
        return 1;
    }
    return 0;
}

#include <iostream>
#include <cmath>
#include <vector>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
using namespace glm;
using std::vector;

double r_s = 1.0; // Schwarschild radius

double phi_step_size = 1e-2;

double du_dphi(double u, double v) {
    return v;
}

double dv_dphi(double u, double v) {
    return -u + 1.5 * r_s * u * u;
}

struct Ray {
    double x, y;          // Cartesian
    double b;             // impact parameter
    double u, phi, v, u0;     // computing coordinates (v = du/dphi)
    vector<vec2> trail;   // the trail of the photon

    Ray(double x0, double b_) {
        x = x0;  y = -b_;  b = b_;
        u = 1/sqrt(x*x + y*y);
        u0 = u;
        phi = atan2(y,x);
        v = sqrt( 1/(b*b) - u*u * (1 - r_s*u) );
        trail.push_back(vec2(x,y));
    }


    void step(double dphi) {
        double k1[2], k2[2], k3[2], k4[2];

        k1[0] = du_dphi(u, v);
        k1[1] = dv_dphi(u, v);

        k2[0] = du_dphi(u + dphi*k1[0]/2, v + dphi*k1[1]/2);
        k2[1] = dv_dphi(u + dphi*k1[0]/2, v + dphi*k1[1]/2);

        k3[0] = du_dphi(u + dphi*k2[0]/2, v + dphi*k2[1]/2);
        k3[1] = dv_dphi(u + dphi*k2[0]/2, v + dphi*k2[1]/2);

        k4[0] = du_dphi(u + dphi*k3[0], v + dphi*k3[1]);
        k4[1] = dv_dphi(u + dphi*k3[0], v + dphi*k3[1]);

        u   += dphi*(k1[0] + 2*k2[0] + 2*k3[0] + k4[0])/6;
        v   += dphi*(k1[1] + 2*k2[1] + 2*k3[1] + k4[1])/6;
        phi += dphi;
        x = cos(phi)/u;  y = sin(phi)/u;
        trail.push_back(vec2(x,y));
    }

    void trace(int step_limit=100'000) {
        int n = 0;
        while (u < 1/r_s && !(v < 0 && u < u0) && n < step_limit) {
            step(phi_step_size);
            n++;
        }
    }
};

int main() {
    Ray ray1(-100, 2);
    ray1.trace();
    for (const vec2& p : ray1.trail) {
        std::cout << p.x << " " << p.y << "\n";
    }
}

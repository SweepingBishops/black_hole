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

void drawDisk(double R, int n = 64) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(0, 0);                       // center: shared by every triangle
    for (int i = 0; i <= n; ++i) {          // <= n repeats the first rim point to close it
        double a = 2 * M_PI * i / n;
        glVertex2f(R * cos(a), R * sin(a));
    }
    glEnd();
}

void drawRing(double R, int n = 64) {
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < n; ++i) {
        double a = 2 * M_PI * i / n;
        glVertex2f(R * cos(a), R * sin(a));
    }
    glEnd();
}

struct Camera {
    dvec3 pos, forward, right, up;

    Camera(double x, double y, double z) {
        pos = dvec3(x,y,z);
        forward = - normalize(pos);
        right = normalize( cross(forward, dvec3(0,0,1)) );
        up = cross(right, forward);
    }
};

struct Ray {
    double x, y;          // Cartesian
    double b;             // impact parameter
    double u, phi, v, u0;     // computing coordinates (v = du/dphi)
    vector<vec2> trail;   // the trail of the photon
    int capture_flag = 0;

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

        if (u > 1/r_s) capture_flag = 1;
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
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);   // before glfwInit
    if (!glfwInit()) return 1;
    GLFWwindow* win = glfwCreateWindow(1366, 768, "Photon orbits", nullptr, nullptr);
    if (!win) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);                              // vsync, no flicker

    vector<Ray> rays;
    double x = -100;
   // Ray ray1(x, 2.602);
   // ray1.trace();
   // rays.push_back(ray1);
    for (double b = 2.61; b <= 4.46; b += 0.01){
        Ray ray(x, b);
        ray.trace();
        rays.push_back(ray);
    }
    for (double b = 2.603; b < 2.605; b += 0.002){
        Ray ray(x, b);
        ray.trace();
        rays.push_back(ray);
    }
    for (double b = 2.59; b <= 2.598; b += 0.0001){
        Ray ray(x, b);
        ray.trace();
        rays.push_back(ray);
    }


    while (!glfwWindowShouldClose(win)) {
        int w, h;
        glfwGetFramebufferSize(win, &w, &h);
        glViewport(0, 0, w, h);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        double halfH = 10.0, halfW = halfH * w / (double)h;
        glOrtho(-halfW, halfW, -halfH, halfH, -1, 1);  // world units = r_s

        glClearColor(0.05, 0.05, 0.1, 1.0);
        glClear(GL_COLOR_BUFFER_BIT);

        glColor3f(0.2, 0.2, 0.2); drawDisk(r_s);

        for (const Ray& ray: rays) {
            if (ray.capture_flag == 1) {
                glColor3f(0.88, 0.5, 0.5);
            } else {
                glColor3f(0.88, 0.88, 0.88);
            }

            glBegin(GL_LINE_STRIP);
            for (const vec2& point: ray.trail) {
                glVertex2f(point.x, point.y);
            }
            glEnd();
        }
        glColor3f(0.1, 1.0, 0.0); drawRing(1.5*r_s);

        glfwSwapBuffers(win);
        glfwPollEvents();
    }
    glfwTerminate();
}

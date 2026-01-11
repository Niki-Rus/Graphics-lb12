#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <string>

using namespace std;

struct Point3D {
    double x, y, z;
};

struct Point2D {
    int x, y;
};

const int IMG_WIDTH = 800;
const int IMG_HEIGHT = 800;
vector<unsigned char> frameBuffer(IMG_WIDTH* IMG_HEIGHT * 3, 255);

void setPixel(int x, int y, unsigned char r, unsigned char g, unsigned char b) {
    if (x < 0 || x >= IMG_WIDTH || y < 0 || y >= IMG_HEIGHT) return;
    int index = (y * IMG_WIDTH + x) * 3;
    frameBuffer[index] = r;
    frameBuffer[index + 1] = g;
    frameBuffer[index + 2] = b;
}

void drawLine(Point2D p1, Point2D p2, unsigned char r, unsigned char g, unsigned char b) {
    int x0 = p1.x;
    int y0 = p1.y;
    int x1 = p2.x;
    int y1 = p2.y;
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;

    while (true) {
        setPixel(x0, y0, r, g, b);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void savePPM(const string& filename) {
    ofstream ofs(filename);
    ofs << "P3\n" << IMG_WIDTH << " " << IMG_HEIGHT << "\n255\n";
    for (int i = 0; i < IMG_WIDTH * IMG_HEIGHT * 3; i += 3) {
        ofs << (int)frameBuffer[i] << " " << (int)frameBuffer[i + 1] << " " << (int)frameBuffer[i + 2] << "\n";
    }
    ofs.close();
}

Point3D rotate(Point3D p, double angX, double angY) {
    double radX = angX * 3.14159265 / 180.0;
    double radY = angY * 3.14159265 / 180.0;

    double y1 = p.y * cos(radX) - p.z * sin(radX);
    double z1 = p.y * sin(radX) + p.z * cos(radX);
    double x1 = p.x;

    double x2 = x1 * cos(radY) + z1 * sin(radY);
    double z2 = -x1 * sin(radY) + z1 * cos(radY);
    double y2 = y1;

    return { x2, y2, z2 };
}

Point2D project(Point3D p) {
    Point3D rot = rotate(p, 30, -45);
    double scale = 100.0;
    return { (int)(rot.x * scale + IMG_WIDTH / 2), (int)(-rot.y * scale + IMG_HEIGHT / 2) };
}

long long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

double nCr(int n, int i) {
    return (double)factorial(n) / (factorial(i) * factorial(n - i));
}

double bernstein(int n, int i, double t) {
    return nCr(n, i) * pow(t, i) * pow(1.0 - t, n - i);
}

Point3D getBezierPoint(double u, double v, const vector<vector<Point3D>>& cps) {
    Point3D p = { 0, 0, 0 };
    int n = 3;
    int m = 3;

    for (int i = 0; i <= n; i++) {
        for (int j = 0; j <= m; j++) {
            double b = bernstein(n, i, u) * bernstein(m, j, v);
            p.x += cps[i][j].x * b;
            p.y += cps[i][j].y * b;
            p.z += cps[i][j].z * b;
        }
    }
    return p;
}

void taskBezier() {
    int tess;
    cout << "Enter tessellation level (e.g. 20): ";
    cin >> tess;

    vector<vector<Point3D>> cps = {
        { {-1.5, -1.5, 2.0}, {-0.5, -1.5, 0.0}, {0.5, -1.5, -1.0}, {1.5, -1.5, 2.0} },
        { {-1.5, -0.5, 0.0}, {-0.5, -0.5, 3.0}, {0.5, -0.5, 3.0}, {1.5, -0.5, 0.0} },
        { {-1.5,  0.5, 0.0}, {-0.5,  0.5, 3.0}, {0.5,  0.5, 3.0}, {1.5,  0.5, 0.0} },
        { {-1.5,  1.5, 2.0}, {-0.5,  1.5, 0.0}, {0.5,  1.5, -1.0}, {1.5,  1.5, 2.0} }
    };

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            drawLine(project(cps[i][j]), project(cps[i][j + 1]), 200, 200, 200);
            drawLine(project(cps[j][i]), project(cps[j + 1][i]), 200, 200, 200);
        }
    }

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            Point2D p = project(cps[i][j]);
            setPixel(p.x, p.y, 255, 0, 0);
            setPixel(p.x + 1, p.y, 255, 0, 0);
            setPixel(p.x, p.y + 1, 255, 0, 0);
        }
    }

    for (int i = 0; i < tess; i++) {
        for (int j = 0; j < tess; j++) {
            double u = (double)i / tess;
            double v = (double)j / tess;
            double u1 = (double)(i + 1) / tess;
            double v1 = (double)(j + 1) / tess;

            Point3D p1 = getBezierPoint(u, v, cps);
            Point3D p2 = getBezierPoint(u1, v, cps);
            Point3D p3 = getBezierPoint(u, v1, cps);

            drawLine(project(p1), project(p2), 0, 0, 255);
            drawLine(project(p1), project(p3), 0, 0, 255);
        }
    }
    savePPM("bezier.ppm");
    cout << "Saved to bezier.ppm" << endl;
}

void taskDooSabin() {
    Point3D face[4] = {
        {-2.0, -2.0, 0.0}, {2.0, -2.0, 0.0}, {2.0, 2.0, 0.0}, {-2.0, 2.0, 0.0}
    };

    for (int i = 0; i < 4; i++) {
        drawLine(project(face[i]), project(face[(i + 1) % 4]), 200, 200, 200);
        Point2D p = project(face[i]);
        setPixel(p.x, p.y, 255, 0, 0);
    }

    Point3D center = { 0, 0, 0 };
    for (int i = 0; i < 4; i++) {
        center.x += face[i].x;
        center.y += face[i].y;
        center.z += face[i].z;
    }
    center.x /= 4.0; center.y /= 4.0; center.z /= 4.0;

    Point3D newPoints[4];
    for (int i = 0; i < 4; i++) {
        int prev = (i - 1 + 4) % 4;
        int next = (i + 1) % 4;

        Point3D mid1 = { (face[i].x + face[prev].x) / 2.0, (face[i].y + face[prev].y) / 2.0, (face[i].z + face[prev].z) / 2.0 };
        Point3D mid2 = { (face[i].x + face[next].x) / 2.0, (face[i].y + face[next].y) / 2.0, (face[i].z + face[next].z) / 2.0 };

        newPoints[i].x = (face[i].x + mid1.x + mid2.x + center.x) / 4.0;
        newPoints[i].y = (face[i].y + mid1.y + mid2.y + center.y) / 4.0;
        newPoints[i].z = (face[i].z + mid1.z + mid2.z + center.z) / 4.0;
    }

    for (int i = 0; i < 4; i++) {
        drawLine(project(newPoints[i]), project(newPoints[(i + 1) % 4]), 0, 128, 0);
        Point2D p = project(newPoints[i]);
        setPixel(p.x, p.y, 0, 0, 255);
        setPixel(p.x + 1, p.y, 0, 0, 255);
    }

    savePPM("doosabin.ppm");
    cout << "Saved to doosabin.ppm" << endl;
}

int main() {
    int choice;
    cout << "1. Bezier Surface\n2. Doo-Sabin\nChoice: ";
    cin >> choice;

    if (choice == 1) taskBezier();
    else if (choice == 2) taskDooSabin();

    return 0;
}
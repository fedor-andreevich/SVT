#include "inmost.h"
#include <cmath>
#include <iostream>

using namespace INMOST;
using namespace std;

const double CX = 22.7;
const double CY = 47.0;

int main(int argc, char ** argv)
{
    if (argc < 2) {
        cout << "Usage: " << argv[0] << " mesh.vtk" << endl;
        return 1;
    }

    Mesh m;
    m.Load(argv[1]);
    cout << "Loaded mesh: " << m.NumberOfNodes() << " nodes, "
         << m.NumberOfCells() << " cells" << endl;

    Tag normal = m.CreateTag("normal", DATA_REAL, NODE, NONE, 3);

    for (Mesh::iteratorNode it = m.BeginNode(); it != m.EndNode(); ++it) {
        Storage::real_array coords = it->Coords();  

        double rx = coords[0] - CX;
        double ry = coords[1] - CY;

        it->RealArray(normal)[0] = -ry;
        it->RealArray(normal)[1] =  rx;
        it->RealArray(normal)[2] =  0.0;
    }

    m.Save("result.vtk");
    cout << "Saved result.vtk (vector tag 'normal' on nodes)" << endl;
    return 0;
}

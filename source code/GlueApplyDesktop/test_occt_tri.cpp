#define _USE_MATH_DEFINES
#include <cmath>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRep_Tool.hxx>
#include <Poly_Triangulation.hxx>
#include <Poly_Triangle.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Pnt.hxx>
#include <iostream>

int main() {
    Handle(Poly_Triangulation) tri = new Poly_Triangulation(3, 1, false);
    tri->SetNode(1, gp_Pnt(0, 0, 0));
    tri->SetNode(2, gp_Pnt(1, 0, 0));
    tri->SetNode(3, gp_Pnt(0, 1, 0));
    tri->SetTriangle(1, Poly_Triangle(1, 2, 3));
    
    Standard_Integer n1, n2, n3;
    tri->Triangle(1).Get(n1, n2, n3);
    gp_Pnt p1 = tri->Node(n1);
    std::cout << "Triangle nodes: " << n1 << ", " << n2 << ", " << n3 << " at " << p1.X() << "\n";
    return 0;
}

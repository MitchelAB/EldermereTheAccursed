// Build with MSVC or another C++17 compiler. No dependency on the engine.
#include "../Source/WarlockStory/Private/PassageArchitecture.h"
#include <fstream>
#include <iostream>
#include <string>
#include <iomanip>

using namespace PassageArchitecture;

static bool Check(Style Look,const std::string& File)
{
    std::ofstream Out(File+".obj");
    Out << std::setprecision(10);
    const char* Rooms[]={"Lesson","Gallery","Beast","Escape"};
    const char* Materials[]={"Stone","Side","Paving","Oak","Iron","Bronze","Recess","Slate","Water"};
    Builder B;
    int Count=0,Water=0;
    for (int R=0;R<int(Zone::Count);++R)
    {
        B.Build(Look,Zone(R));
        if (B.Faces.empty()) return false;
        Out<<"o "<<Rooms[R]<<"\n";
        int Last=-1;
        for (const auto& Tri:B.Faces)
        {
            const auto N=(Tri.B-Tri.A).Cross(Tri.C-Tri.A);
            if (!std::isfinite(N.Length()) || N.Length()<.0001) return false;
            if (Tri.Finish==Surface::Water)
            {
                if (N.z<=0 || Look!=Style::BuriedSettlement) return false;
                ++Water;
            }
            if (Last!=int(Tri.Finish))
            {
                Last=int(Tri.Finish);
                Out<<"usemtl "<<Materials[Last]<<"\n";
            }
            for (const auto P:{Tri.A,Tri.B,Tri.C})
            {
                if (std::abs(P.x)>905 || P.y < -1920 || P.y>910 || P.z < -6 || P.z>460)
                {
                    std::cerr<<"Out of shell "<<P.x<<" "<<P.y<<" "<<P.z<<"\n";
                    return false;
                }
                Out<<"v "<<P.x*.01<<" "<<-P.y*.01<<" "<<P.z*.01<<"\n";
            }
            const int Id=Count*3+1;
            Out<<"f "<<Id<<" "<<Id+2<<" "<<Id+1<<"\n";
            ++Count;
        }
    }
    std::cout<<File<<" "<<Count<<" triangles, "<<Water<<" water faces\n";
    return Out.good() && Count<60000 && ((Water>0)==(Look==Style::BuriedSettlement));
}

int main()
{
    return Check(Style::Crypt,"Crypt") && Check(Style::Fortress,"Fortress") &&
        Check(Style::BuriedSettlement,"BuriedSettlement") ? 0 : 1;
}

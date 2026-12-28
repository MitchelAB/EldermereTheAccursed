#pragma once

// Centimetres in the First Passage shell. Shared by the Unreal renderer and
// the offline mesh/clearance check. The map owns collision and navigation.
#include <cmath>
#include <vector>

namespace PassageArchitecture
{
enum class Style { Crypt, Fortress, BuriedSettlement };
enum class Zone { Lesson, Gallery, Beast, Escape, Count };
enum class Surface { Stone, StoneSide, Paving, Oak, Iron, Bronze, Recess, Slate, Water, Count };

struct Point
{
    double x,y,z;
    Point operator+(Point B) const { return {x+B.x,y+B.y,z+B.z}; }
    Point operator-(Point B) const { return {x-B.x,y-B.y,z-B.z}; }
    Point operator*(double S) const { return {x*S,y*S,z*S}; }
    Point Cross(Point B) const { return {y*B.z-z*B.y,z*B.x-x*B.z,x*B.y-y*B.x}; }
    double Length() const { return std::sqrt(x*x+y*y+z*z); }
    Point Unit() const { return *this*(1./Length()); }
};

struct Triangle { Point A,B,C; Surface Finish; };
constexpr Point Up{0,0,1}, East{1,0,0}, North{0,1,0};
constexpr double Tau=6.283185307179586;

// A facade's local X follows the wall. Positive depth points into the room.
struct Frame
{
    Point Origin,Along;
    Point At(double X,double Depth,double Height) const
    {
        return Origin+Along*X+Up.Cross(Along)*Depth+Up*Height;
    }
};

struct Builder
{
    std::vector<Triangle> Faces;
    void Face(Surface M,Point A,Point B,Point C)
    {
        // World-aligned stone textures need the matching projection on each face.
        if (M==Surface::Stone)
        {
            const auto N=(B-A).Cross(C-A);
            if (std::abs(N.z)>std::abs(N.x) && std::abs(N.z)>std::abs(N.y)) M=Surface::Paving;
            else if (std::abs(N.y)>std::abs(N.x)) M=Surface::StoneSide;
        }
        Faces.push_back({A,B,C,M});
    }
    void Quad(Surface M,Point A,Point B,Point C,Point D)
    {
        Face(M,A,B,C);
        Face(M,A,C,D);
    }

    // A chamfered section with optional taper. U is the width axis.
    void Beam(Surface M,Point A,Point B,double Width,double Depth,Point U,double Taper=1.)
    {
        const auto Dir=(B-A).Unit();
        const auto V=Dir.Cross(U).Unit();
        U=V.Cross(Dir);
        const double W=Width*.5,H=Depth*.5,E=(W<H?W:H)*.25;
        const Point Ring[]={U*(W-E)-V*H,U*W-V*(H-E),U*W+V*(H-E),U*(W-E)+V*H,
                            V*H-U*(W-E),V*(H-E)-U*W,U*(-W)-V*(H-E),U*(E-W)-V*H};
        for (int I=0;I<8;++I)
        {
            const auto P=Ring[I], Q=Ring[(I+1)%8];
            Quad(M,A+P,A+Q,B+Q*Taper,B+P*Taper);
            if (I>0 && I<7)
            {
                Face(M,A+Ring[0],A+Q,A+P);
                Face(M,B+Ring[0]*Taper,B+P*Taper,B+Q*Taper);
            }
        }
    }

    void Bar(const Frame& F,Surface M,double X,double D,double Z,double Width,double Depth,double Height)
    {
        Beam(M,F.At(X-Width*.5,D,Z),F.At(X+Width*.5,D,Z),Height,Depth,Up);
    }
    void Post(const Frame& F,Surface M,double X,double D,double Z,double Top,double Width,double Depth)
    {
        Beam(M,F.At(X,D,Z),F.At(X,D,Top),Width,Depth,F.Along);
    }
    void Strut(const Frame& F,Surface M,double X,double Z,double X2,double Z2,double D,double Width,double Depth)
    {
        Beam(M,F.At(X,D,Z),F.At(X2,D,Z2),Depth,Width,Up.Cross(F.Along));
    }
    // Two arcs rise to a pointed crown. A finer inner roll catches the grazing light.
    void Arch(const Frame& F,double D,double Span,double Spring,double Rise,double Thickness)
    {
        for (double Sign:{-1.,1.})
        {
            for (int I=0;I<8;++I)
            {
                const double A=I/8.,B=(I+1)/8.;
                const double X=Sign*Span*(1.-A*A), X2=Sign*Span*(1.-B*B);
                Strut(F,Surface::Stone,X,Spring+Rise*A,X2,Spring+Rise*B,D,Thickness,Thickness);
                Strut(F,Surface::Bronze,X*.925,Spring+Rise*A*.92,X2*.925,Spring+Rise*B*.92,
                      D+Thickness*.42,Thickness*.18,Thickness*.21);
            }
        }
    }

    // Stone burial recesses, tapering shafts, layered lids and bronze seal.
    void CryptBay(const Frame& F,double S,double Depth,int Index)
    {
        const auto Stone=Surface::Stone;
        const auto Brass=Surface::Bronze;
        const double W=61*S;
        Bar(F,Surface::Recess,0,1,92*S,W*2,4,184*S);
        for (double Sign:{-1.,1.})
        {
            const double X=Sign*W;
            Post(F,Stone,X,9,0,184*S,14*S,17);
            for (double Z:{20.,165.,181.}) Bar(F,Stone,X,10,Z*S,22*S,21,7*S);
            for (int I=0;I<8;++I)
            {
                const double A=I/8.,B=(I+1)/8.;
                const auto P=F.At(Sign*W*(1.-A*A),2,(182+87*A)*S);
                const auto Q=F.At(Sign*W*(1.-B*B),2,(182+87*B)*S);
                if (Sign<0) Face(Surface::Recess,F.At(0,2,182*S),P,Q);
                else Face(Surface::Recess,F.At(0,2,182*S),Q,P);
            }
        }
        Arch(F,10,W,182*S,87*S,14*S);
        // Shoulder-cut stone ledger with a raised central spine. Some bays
        // have lost their seal, exposing the inner grille.
        const double D=Depth*.53;
        const bool Open=Index%4==2;
        if (Open)
        {
            for (int I=-2;I<=2;++I) Post(F,Surface::Iron,19*S*I,6,20*S,179*S,4,5);
            Bar(F,Surface::Iron,0,7,152*S,111*S,6,6);
        }
        else
        {
            Beam(Stone,F.At(0,6,23*S),F.At(0,6,160*S),62*S,10,F.Along,1.35);
            for (double Sign:{-1.,1.})
            {
                Strut(F,Stone,Sign*31*S,24*S,Sign*43*S,161*S,12,6,6);
                Strut(F,Stone,Sign*43*S,161*S,Sign*22*S,191*S,12,6,6);
            }
            Bar(F,Stone,0,6,175*S,46*S,10,33*S);
            Post(F,Brass,0,13,42*S,174*S,3,3);
            for (double Sign:{-1.,1.})
            {
                Strut(F,Brass,0,157*S,Sign*20*S,123*S,14,3,3);
                Strut(F,Brass,Sign*20*S,123*S,0,89*S,14,3,3);
            }
        }
        Bar(F,Stone,0,D,30*S,115*S,Depth*.86,13*S);
        Bar(F,Stone,0,D,40*S,96*S,Depth*.63,8*S);
        for (double Sign:{-1.,1.})
        {
            Strut(F,Stone,Sign*48*S,41*S,0,54*S,D,7*S,Depth*.68);
            Strut(F,Brass,Sign*33*S,184*S,0,229*S,6,3,5);
        }
        Bar(F,Stone,0,Depth*.5,11*S,143*S,Depth,22*S);
    }

    // A barred firing slit and an oak fighting platform supported on corbels.
    void FortBay(const Frame& F,double S,double Depth,int Index)
    {
        const auto Metal=Surface::Iron;
        const auto Wood=Surface::Oak;
        if (Index%3==1)
        {
            Bar(F,Surface::Recess,0,1,153*S,58*S,4,171*S);
            for (int I=-2;I<=2;++I) Post(F,Metal,I*11*S,6,67*S,237*S,3.5,5);
            for (double H:{82.,175.,226.}) Bar(F,Metal,0,8,H*S,63*S,5,5);
        }
        else
        {
            Bar(F,Surface::Slate,0,2,149*S,65*S,6,175*S);
            Bar(F,Surface::Recess,0,7,149*S,11*S,6,118*S);
            Bar(F,Surface::Recess,0,6,157*S,51*S,6,10*S);
            for (double X:{-21.,21.})
            {
                Post(F,Surface::Stone,X*S,8,66*S,151*S,28*S,13);
                Post(F,Surface::Stone,X*S,8,163*S,240*S,28*S,13);
            }
        }
        Bar(F,Surface::Stone,0,11,18*S,158*S,23,36*S);
        for (double Sign:{-1.,1.})
        {
            const double X=Sign*52*S;
            Post(F,Surface::Slate,X,7,0,258*S,42*S,14);
            for (int I=0;I<6;++I)
                Bar(F,Surface::Stone,X,10,(19+40*I)*S,(I%2 ? 37:42)*S,18,38*S);
            Beam(Wood,F.At(X,4,199*S),F.At(X,Depth,256*S),14*S,16*S,F.Along);
            Bar(F,Metal,X,Depth,263*S,14,6,28);
            for (double H:{253.,272.}) Bar(F,Surface::Bronze,X,Depth+4,H*S,4,3,4);
        }
        Bar(F,Wood,0,Depth*.5,263*S,153*S,Depth,18*S);
        Bar(F,Surface::Stone,0,11,63*S,76*S,22,11*S);
        Bar(F,Metal,0,Depth,263*S,151*S,3,3);
    }

    // A half-buried timber frontage. Vary shutters and rake between adjoining houses.
    void MarshBay(const Frame& F,double S,double Depth,int Index)
    {
        const auto Wood=Surface::Oak;
        const auto Metal=Surface::Iron;
        const double Apex=(Index%2 ? 268:284)*S;
        Bar(F,Surface::Recess,0,2,106*S,137*S,6,210*S);
        for (int I=-4;I<=4;++I)
        {
            const double X=I*15*S;
            const double Top=Apex-std::abs(X)*.94;
            Post(F,Wood,X,7,0,Top,14*S,7);
        }
        for (double Sign:{-1.,1.})
        {
            const double X=Sign*68*S;
            Post(F,Wood,X,13,-2,222*S,12,13);
            Strut(F,Wood,0,Apex,X*1.18,Apex-76*S,15,12,Depth);
            Strut(F,Surface::Slate,0,Apex+9,X*1.18,Apex-76*S+9,15,9,Depth+5);
            Strut(F,Wood,X,64*S,0,23*S,13,7,7);
            for (double Z:{19.,27.,175.}) Bar(F,Metal,X,13,Z*S,14,16,4);
        }
        Bar(F,Wood,0,13,207*S,152*S,15,11);
        Bar(F,Surface::Recess,0,12,135*S,86*S,4,103*S);
        for (int I=-3;I<=3;++I)
            if ((Index+I)%4!=0) Post(F,Wood,I*12*S,16,(86+(I+3)%4)*S,183*S,10*S,5);
        for (double Z:{81.,186.}) Bar(F,Wood,0,15,Z*S,102*S,14,7*S);
        const double Brace=Index%2 ? -43*S : 43*S;
        Strut(F,Wood,-Brace,88*S,Brace,180*S,20,7,5);
        if (Index%3==0) Strut(F,Wood,Brace,88*S,-Brace,180*S,21,7,5);
        if (Depth>28)
        {
            Bar(F,Wood,0,Depth*.5,23*S,155*S,Depth,10);
            for (double X:{-58.,58.}) Post(F,Wood,X*S,Depth-8,-2,52*S,12,13);
        }
    }

    void Bay(Style Type,Frame F,double Scale,double Depth,int Index)
    {
        switch (Type)
        {
        case Style::Crypt: CryptBay(F,Scale,Depth,Index); break;
        case Style::Fortress: FortBay(F,Scale,Depth,Index); break;
        case Style::BuriedSettlement: MarshBay(F,Scale,Depth,Index); break;
        }
    }

    void Truss(Style Type,Frame F,double Radius,int Index)
    {
        const auto Metal=Surface::Iron;
        const auto Wood=Surface::Oak;
        if (Type==Style::Crypt)
        {
            Arch(F,0,Radius,254,148,21);
            for (double Sign:{-1.,1.})
            {
                Bar(F,Surface::Stone,Sign*Radius,0,249,32,35,14);
                Bar(F,Surface::Stone,Sign*Radius,0,236,24,25,12);
                Post(F,Surface::Stone,Sign*Radius,0,217,232,17,19);
            }
            Bar(F,Surface::Stone,0,0,400,38,31,36);
            return;
        }

        const bool Fort=Type==Style::Fortress;
        const double Yoke=Fort ? 338:306+(Index%3)*10;
        Bar(F,Wood,0,0,Yoke,Radius*2+24,27,Fort?32:18);
        for (double Sign:{-1.,1.})
        {
            const double X=Sign*Radius;
            Strut(F,Wood,X,233,X*.61,Yoke,0,Fort?22:11,18);
            Strut(F,Wood,X,Yoke,0,427,0,Fort?19:13,16);
            Post(F,Wood,X,0,222,Yoke,17,22);
            Bar(F,Metal,X*.6,0,Yoke,15,31,Fort?35:21);
            for (double D:{-16.,16.}) Bar(F,Surface::Bronze,X*.6,D,Yoke,6,4,6);
        }
        if (!Fort)
        {
            Post(F,Wood,0,0,Yoke,427,12,15);
            for (double Sign:{-1.,1.})
                Strut(F,Wood,0,Yoke,Sign*Radius*.38,378,0,8,10);
            return;
        }

        if (Index%2!=0) return;
        // Raised portcullis. Teeth remain well above the capsule and the camera.
        Bar(F,Metal,0,0,301,Radius*2,9,9);
        const int Bars=int((Radius-24)/32);
        for (int I=-Bars;I<=Bars;++I)
        {
            const double X=I*32.;
            Post(F,Metal,X,0,292,423,7,9);
            Beam(Metal,F.At(X,0,293),F.At(X,0,261),12,13,F.Along,.08);
            for (double D:{-5.,5.}) Bar(F,Surface::Bronze,X,D,301,4,4,4);
        }
    }

    void Flood(double X,double Y,double Width,double Length,double Z)
    {
        Quad(Surface::Water,{X,Y,Z},{X+Width,Y,Z},{X+Width,Y+Length,Z},{X,Y+Length,Z});
    }
    void Walkway(const Frame& F,int Boards,double Width)
    {
        for (int I=0;I<Boards;++I)
        {
            const double D=I*21.+10.;
            const double Shift=3.3*std::sin(7.71*I);
            Bar(F,Surface::Oak,Shift,D,.45+.15*std::sin(I*2.4),Width,19.8,4.6);
            for (double Sign:{-1.,1.})
                Bar(F,Surface::Iron,Sign*(Width*.5-12),D,2.8,2,2,.6);
        }
    }

    void Build(Style Type,Zone Room)
    {
        Faces.clear();
        const bool Wet=Type==Style::BuriedSettlement;
        switch (Room)
        {
        case Zone::Lesson:
            // The gate lies at Y=169. Leave the candle and tutorial marker exposed.
            Bay(Type,{{286,-78,0},North},.91,20,0);
            Bay(Type,{{-20,391,0},East*(-1)},.97,20,1);
            Bay(Type,{{-871,-135,0},North*(-1)},1.05,22,2);
            Bay(Type,{{871,30,0},North},1.,21,3);
            for (int I=0;I<3;++I)
                Truss(Type,{{-645.+350*I,25,0},North},362,I);
            if (Wet)
            {
                Flood(-870,-340,1156,730,1.3);
                Flood(314,-340,556,391,1.3);
                Walkway({{-806,28,0},North*(-1)},45,157);
                Walkway({{130,52,0},East},9,130);
            }
            break;
        case Zone::Gallery:
            Bay(Type,{{865,-1678,0},North},1.05,22,2);
            // South piers are 220 cm apart. Keep fixtures inside their plinth line.
            for (int I=0;I<7;++I)
                Bay(Type,{{-630.+220*I,-1886,0},East},1.16,58,I);
            for (int I=0;I<5;++I)
                Bay(Type,{{-438.+214*I,-1219,0},East*(-1)},.97,18,I);
            for (int I=0;I<3;++I)
                Truss(Type,{{-520.+440*I,-1550,0},North},326,I);
            if (Wet)
            {
                Flood(-865,-1885,1730,685,1.25);
                Flood(-865,-1200,847,829,1.25);
                Walkway({{-678,-418,0},East*(-1)},40,146);
                Walkway({{-759,-1346,0},North*(-1)},73,158);
                Walkway({{708,-1260,0},East},17,145);
            }
            break;
        case Zone::Beast:
            for (int I=0;I<3;++I)
            {
                Bay(Type,{{172.+264*I,-369,0},East*(-1)},1.1,22,I);
                Bay(Type,{{865,-548.-225*I,0},North},1.06,21,I);
            }
            Truss(Type,{{441,-644,0},East},412,0);
            Truss(Type,{{441,-968,0},East},412,1);
            if (Wet)
            {
                Flood(18,-1200,847,829,1.25);
                Walkway({{285,-802,0},North*(-1)},24,173);
            }
            break;
        case Zone::Escape:
            for (int I=0;I<3;++I)
                Bay(Type,{{-300.+245*I,871,0},East*(-1)},.94,20,I);
            Truss(Type,{{-364,644,0},North},215,0);
            Truss(Type,{{425,644,0},North},215,1);
            if (Wet) Flood(-870,420,1418,450,.95);
            break;
        case Zone::Count: break;
        }
    }
};
}

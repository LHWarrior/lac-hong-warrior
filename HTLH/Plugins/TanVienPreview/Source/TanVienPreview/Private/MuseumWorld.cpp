#include "MuseumWorld.h"
#include "TanVienPreview.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
ATVMuseumFoliage::ATVMuseumFoliage(){
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));RootComponent->SetMobility(EComponentMobility::Static);
 Trunks=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Trunks"));Crowns=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Crowns"));Rocks=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Rocks"));Understory=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Understory"));
 for(auto C:{Trunks,Crowns,Rocks,Understory}){C->SetupAttachment(RootComponent);C->SetMobility(EComponentMobility::Static);C->bAutoRebuildTreeOnInstanceChanges=false;C->SetCollisionProfileName((C==Trunks || C==Rocks)?TEXT("BlockAll"):TEXT("NoCollision"));C->SetCanEverAffectNavigation(C==Trunks || C==Rocks);C->SetCullDistances(18000,22000);}
}
void ATVMuseumFoliage::FinishPopulation(){for(auto C:{Trunks,Crowns,Rocks,Understory})C->BuildTreeIfOutdated(false,true);}
static float Smooth(float T){T=FMath::Clamp(T,0.f,1.f);return T*T*(3-2*T);}
static const TArray<TArray<FVector>>& ForestTrails(){
 static TArray<TArray<FVector>> Paths=[](){
  TArray<TArray<FVector>> Controls={
   {FVector(-6480,3240,0),FVector(-7900,3700,0),FVector(-8600,4700,0),FVector(-9500,6000,600),FVector(-11000,6500,1200),FVector(-10300,7400,850),FVector(-10300,8500,450),FVector(-11300,8500,200),FVector(-11475,7425,200)},
   {FVector(-13095,7425,200),FVector(-14580,7425,400),FVector(-15400,6200,900),FVector(-14200,4600,1300),FVector(-14580,3240,1600),FVector(-16500,3240,1700),FVector(-18765,3240,1900),FVector(-20992,3240,1900),FVector(-22410,3240,1800)},
   {FVector(-14580,3240,1600),FVector(-13095,3240,1200)},
   {FVector(-11475,3240,1000),FVector(-10700,4200,950),FVector(-11000,5000,1100),FVector(-11000,6500,1200)}};
  TArray<TArray<FVector>> Result;
  for(const auto& C:Controls){TArray<FVector> P;for(int I=0;I<C.Num()-1;++I)for(int K=0;K<12;++K){float T=K/12.f;FVector A=C[FMath::Max(0,I-1)],B=C[I],D=C[I+1],E=C[FMath::Min(C.Num()-1,I+2)];P.Add(.5*((2*B)+(-A+D)*T+(2*A-5*B+4*D-E)*T*T+(-A+3*B-3*D+E)*T*T*T));}P.Add(C.Last());Result.Add(P);}return Result;
 }();return Paths;
}
float ATVMuseumTerrain::SurfaceHeight(float X,float Y){
 const FVector Anchors[]={FVector(-6480,3240,0),FVector(-11000,6500,1200),FVector(-10700,4400,950),FVector(-11300,8500,200),FVector(-14580,7425,400),FVector(-14580,3240,1600),FVector(-18765,3240,1900),FVector(-22410,3240,1800)};
 double Sum=0,Weight=0;for(const FVector& P:Anchors){double D=FMath::Square(X-P.X)+FMath::Square(Y-P.Y)+160000;double W=1/(D*D);Sum+=W*P.Z;Weight+=W;}
 float H=float(Sum/Weight)+100*FMath::Sin(X/1400)*FMath::Cos(Y/1100)+45*FMath::Sin((X+Y)/600);
 float Best=1.e20f,TrailZ=H;
 for(const auto& Path:ForestTrails())for(int I=1;I<Path.Num();++I){FVector2D A(Path[I-1].X,Path[I-1].Y),B(Path[I].X,Path[I].Y),Q(X,Y),D=B-A;float T=FMath::Clamp(float(FVector2D::DotProduct(Q-A,D)/FMath::Max(D.SizeSquared(),1.)),0.f,1.f);float Dist=(Q-A-T*D).Size();if(Dist<Best){Best=Dist;TrailZ=FMath::Lerp(float(Path[I-1].Z),float(Path[I].Z),T);}}
 H=FMath::Lerp(H,TrailZ,1-Smooth((Best-400)/700));
 // Small gameplay landings; surrounding slopes remain continuous.
 const FVector4 Pads[]={FVector4(-11000,6500,1200,350),FVector4(-11200,8500,200,300),FVector4(-11475,7425,200,220),FVector4(-13095,7425,200,220),FVector4(-14580,7425,400,450),FVector4(-14580,3240,1600,350),FVector4(-11475,3240,1000,220),FVector4(-13095,3240,1200,220),FVector4(-18765,3240,1900,900),FVector4(-22410,3240,1800,450)};
 for(const FVector4& P:Pads){float D=FVector2D::Distance(FVector2D(X,Y),FVector2D(P.X,P.Y));H=FMath::Lerp(H,float(P.Z),1-Smooth((D-P.W)/350));}
 const float Channel=FMath::Abs(X+12285);
 if(Channel<810)H=FMath::Lerp(-1050.f,H,Smooth((Channel-350)/460));
 const float Pass=Smooth((FMath::Abs(Y-3240)-317)/135);
 float Ridge=FMath::Max(0.f,1-FMath::Abs(X-(-16470+400*FMath::Sin((Y-3240)/2000)))/650);
 H+=1800*Ridge*Ridge*Pass;
 Ridge=FMath::Max(0.f,1-FMath::Abs(X-(-20992+240*FMath::Sin((Y-3240)/1500)))/540);
 H+=1500*Ridge*Ridge*Pass;
 // No eastern border wall: a flat, blended campus interface keeps the service exit open.
 float DX=FMath::Max(0.f,-8500-X),DY=FMath::Max(FMath::Max(-7000-Y,Y-8000),0.f);float Campus=1-Smooth(FMath::Sqrt(DX*DX+DY*DY)/1200);
 H=FMath::Lerp(H,0.f,Campus);
 float Edge=FMath::Min(X+24030,FMath::Min(Y+6000,12000-Y));H+=2000*FMath::Square(1-Smooth(Edge/900))*(1-Campus);
 return H;
}
ATVMuseumTerrain::ATVMuseumTerrain(){
 Terrain=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ContinuousForestTerrain"));RootComponent=Terrain;Terrain->SetMobility(EComponentMobility::Static);
 Terrain->SetCollisionProfileName(TEXT("BlockAll"));Terrain->bUseComplexAsSimpleCollision=true;Terrain->bUseAsyncCooking=false;Terrain->SetCanEverAffectNavigation(true);
}
void ATVMuseumTerrain::OnConstruction(const FTransform& T){Super::OnConstruction(T);BuildTerrain();}
void ATVMuseumTerrain::BuildTerrain(){
 constexpr int NX=132,NY=126;TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Tri;
 V.Reserve((NX+1)*(NY+1));N.Reserve(V.Max());UV.Reserve(V.Max());
 for(int Y=0;Y<=NY;++Y)for(int X=0;X<=NX;++X){float PX=-24030+19170.f*X/NX,PY=-6000+18000.f*Y/NY;
  V.Add(FVector(PX,PY,SurfaceHeight(PX,PY)));UV.Add(FVector2D(PX/400,PY/400));
  N.Add(FVector(-(SurfaceHeight(PX+5,PY)-SurfaceHeight(PX-5,PY))/10,-(SurfaceHeight(PX,PY+5)-SurfaceHeight(PX,PY-5))/10,1).GetSafeNormal());
 }
 for(int Y=0;Y<NY;++Y)for(int X=0;X<NX;++X){int A=Y*(NX+1)+X,B=A+1,C=A+NX+1,D=C+1;bool Cut=false;for(auto R:SurfaceCutouts)if(V[A].X<R.Z && V[B].X>R.X && V[A].Y<R.W && V[C].Y>R.Y){Cut=true;break;}if(!Cut)Tri.Append({A,C,B,B,C,D});}
 // UE procedural collision uses the same upward-facing surface as rendering.
 for(int I=0;I<Tri.Num();I+=3)Swap(Tri[I+1],Tri[I+2]);
 const int FrontCount=Tri.Num();for(int I=0;I<FrontCount;I+=3)Tri.Append({Tri[I],Tri[I+2],Tri[I+1]});
 Terrain->CreateMeshSection(0,V,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),true);
 V.Reset();N.Reset();UV.Reset();Tri.Reset();
 for(const auto& Path:ForestTrails()){int Base=V.Num();float Distance=0;for(int I=0;I<Path.Num();++I){FVector D=Path[FMath::Min(I+1,Path.Num()-1)]-Path[FMath::Max(0,I-1)];FVector Side=FVector(-D.Y,D.X,0).GetSafeNormal();if(I)Distance+=FVector::Dist2D(Path[I-1],Path[I]);for(float S:{-1.f,1.f}){FVector P=Path[I]+Side*(180*S);P.Z=SurfaceHeight(P.X,P.Y)+3;V.Add(P);N.Add(FVector::UpVector);UV.Add(FVector2D(S>0?1:0,Distance/500));}if(I){int A=Base+(I-1)*2;Tri.Append({A,A+1,A+2,A+1,A+3,A+2,A+2,A+1,A,A+2,A+3,A+1});}}}
 Terrain->CreateMeshSection(1,V,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
}
ATVMuseumBridge::ATVMuseumBridge(){
 PrimaryActorTick.bCanEverTick=true;RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
 Deck=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LoweringBridge"));Deck->SetupAttachment(RootComponent);Deck->SetMobility(EComponentMobility::Movable);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));Deck->SetStaticMesh(Cube.Object);Deck->SetCollisionProfileName(TEXT("BlockAll"));
 LeftRail=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftRail"));RightRail=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightRail"));
 for(auto Rail:{LeftRail,RightRail}){Rail->SetupAttachment(RootComponent);Rail->SetStaticMesh(Cube.Object);Rail->SetMobility(EComponentMobility::Movable);Rail->SetCollisionProfileName(TEXT("BlockAll"));}
}
void ATVMuseumBridge::OnConstruction(const FTransform& T){Super::OnConstruction(T);Deck->SetRelativeScale3D(FVector(Length/100,Width/100,.4));Deck->SetRelativeLocation(FVector(-Length/2,0,-20));LeftRail->SetRelativeLocation(FVector(-Length/2,-Width/2,62));RightRail->SetRelativeLocation(FVector(-Length/2,Width/2,62));for(auto Rail:{LeftRail,RightRail})Rail->SetRelativeScale3D(FVector(Length/100,.2,1.24));SetActorRotation(FRotator(ClosedPitch,0,0));}
void ATVMuseumBridge::Tick(float D){Super::Tick(D);if(!Control || !Control->IsCompleted || (GateControl && !GateControl->IsOpen))return;Progress=FMath::Min(1.f,Progress+D/2.f);SetActorRotation(FRotator(FMath::Lerp(ClosedPitch,FinalPitch,Progress),0,0));IsLowered=Progress>=1;}






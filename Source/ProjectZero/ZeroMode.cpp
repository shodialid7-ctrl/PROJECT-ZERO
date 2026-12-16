#include "ZeroMode.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "TimerManager.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,ProjectZero,"ProjectZero");
using zero::Screen;
using zero::Vec;
static const TCHAR* Chapters[]={TEXT("ПРИБЫТИЕ"),TEXT("НАРУШЕНИЕ"),TEXT("КОНТУР"),TEXT("НУЛЕВАЯ ПАМЯТЬ"),TEXT("ВЫХОД")};
static const TCHAR* Logs[]={
 TEXT("01   Мы закрыли шахту в 04:17. Через минуту из неё позвонил я сам."),
 TEXT("02   У копии нет памяти о темноте. Погаси свет и иди тихо."),
 TEXT("03   Синие шкафы глушат сигнал. Прячься, пока тебя не видят."),
 TEXT("04   На всех пяти записях один пульс. Твой. Ты уже был здесь."),
 TEXT("05   Передатчик отправит наверх всё, включая того, кто повторяет твой голос.")};
static FString CheckFile(){return FPaths::ProjectSavedDir()/TEXT("zero-v1.sav");}
static FVector WorldAt(Vec P){return FVector(P.x*235,P.y*235,0);}
AZeroMode::AZeroMode(){DefaultPawnClass=AZeroPawn::StaticClass();HUDClass=AZeroHUD::StaticClass();}
void AZeroMode::RestartPlayer(AController* NewPlayer){
 if(NewPlayer&&!NewPlayer->GetPawn())RestartPlayerAtTransform(NewPlayer,FTransform::Identity);
}
AZeroPawn::AZeroPawn(){
 PrimaryActorTick.bCanEverTick=true;
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
 Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));Eye->SetupAttachment(RootComponent);
 Torch=CreateDefaultSubobject<USpotLightComponent>(TEXT("Light"));Torch->SetupAttachment(Eye);
 Torch->SetCastShadows(true);Torch->SetIntensity(27000);Torch->SetAttenuationRadius(1650);
 Torch->SetOuterConeAngle(32);Torch->SetInnerConeAngle(14);
 Shade=CreateDefaultSubobject<USceneComponent>(TEXT("Echo"));Shade->SetupAttachment(RootComponent);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 Cube=Box.Object;Paint=Mat.Object;
}
void AZeroPawn::BeginPlay(){
 Super::BeginPlay();
 FString Raw;
 if(FFileHelper::LoadFileToString(Raw,*CheckFile())&&S.restore(TCHAR_TO_UTF8(*Raw))){
  Level=S.chapter;Stage=S.step;Pages=S.notes;HasSave=true;
 }
 S.start();S.screen=Screen::Title;Build();
}
void AZeroPawn::Save(){
 Level=S.chapter;Stage=S.step;Pages=S.notes;HasSave=true;
 if(!FFileHelper::SaveStringToFile(FString(UTF8_TO_TCHAR(S.checkpoint().c_str())),*CheckFile()))
  S.say("Ошибка записи. Точка доступна только до выхода.");
}
void AZeroPawn::Tone(float Hz,float Seconds,float Strength){
 USoundWaveProcedural* Wave=NewObject<USoundWaveProcedural>(this);
 Wave->SetSampleRate(22050);Wave->NumChannels=1;Wave->Duration=Seconds;
 TArray<int16> PCM;int32 Count=int32(22050*Seconds);PCM.SetNumUninitialized(Count);
 for(int32 I=0;I<Count;I++){
  float U=float(I)/Count;
  PCM[I]=int16(Strength*16000*FMath::Sin(PI*U)*FMath::Sin(2*PI*Hz*Seconds*U*(1-.17f*U)));
 }
 Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),Count*2);
 if(UAudioComponent* Sound=UGameplayStatics::SpawnSound2D(this,Wave)){
  FTimerHandle End;
  GetWorldTimerManager().SetTimer(End,Sound,&UAudioComponent::Stop,Seconds+.05f,false);
 }
}
void AZeroPawn::Build(){
 for(auto* Part:Pieces)if(IsValid(Part))Part->DestroyComponent();
 Pieces.Reset();
 TMap<uint32,UMaterialInstanceDynamic*> Palette;
 auto Box=[&](FVector Pos,FVector Size,uint32 RGB,USceneComponent* Parent=nullptr){
  auto* M=NewObject<UStaticMeshComponent>(this);Pieces.Add(M);M->SetupAttachment(Parent?Parent:RootComponent);
  M->SetStaticMesh(Cube);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetRelativeLocation(Pos);M->SetRelativeScale3D(Size/100.);
  auto*& Tint=Palette.FindOrAdd(RGB);
  if(!Tint&&Paint){Tint=UMaterialInstanceDynamic::Create(Paint,this);
   Tint->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor(RGB>>16,(RGB>>8)&255,RGB&255)));}
  if(Tint)M->SetMaterial(0,Tint);
  M->RegisterComponent();
 };
 auto Glow=[&](FVector Pos,FLinearColor Color,float Radius,float Power,USceneComponent* Parent=nullptr){
  auto* L=NewObject<UPointLightComponent>(this);Pieces.Add(L);L->SetupAttachment(Parent?Parent:RootComponent);
  L->SetRelativeLocation(Pos);L->SetLightColor(Color);L->SetCastShadows(false);L->SetAttenuationRadius(Radius);
  L->SetIntensity(Power);L->RegisterComponent();
 };
 Box({1997,1527,-11},{3995,3055,22},0x343f43);
 Box({1997,1527,331},{3995,3055,22},0x192532);
 for(int I=0;I<zero::N;I++){
  const FVector P=WorldAt(zero::center(I));char C=S.map[I];
  if(S.solid(I)){
   Box(P+FVector(0,0,160),{235,235,320},C=='D'?0xa74019:0x697574);
   Box(P+FVector(0,0,105),{237,237,19},S.step>=2?0x852416:0x164654);
   Box(P+FVector(0,0,25),{238,238,50},0x263535);
   continue;
  }
  Box(P+FVector(0,0,0),{232,232,2},0x404849);
  if((I%zero::W+I/zero::W)%4==0){
   Box(P+FVector(0,0,313),{126,24,12},0xd2feff);
   Glow(P+FVector(0,0,280),S.step>=2&&I%3==0?FLinearColor(1,.09f,.02f):FLinearColor(.44f,.76f,1),680,4900);
  }
  if(C=='.'||C=='M'||C=='S')continue;
  uint32 Color=C=='H'?0x2277ee:C=='N'?0xffffff:C=='X'?0x19ee98:0xffb52a;
  double Tall=C=='H'?202:C=='X'?240:95;
  Box(P+FVector(0,0,Tall/2),{58,58,Tall},0x1a2529);
  Box(P+FVector(0,0,Tall-10),{62,62,16},Color);
  Box(P+FVector(0,0,Tall+8),{36,24,16},Color);
  Glow(P+FVector(0,0,Tall+33),FLinearColor::FromSRGBColor(FColor(Color>>16,(Color>>8)&255,Color&255)),245,980);
  for(int J=0;J<4;J++){
   auto* Label=NewObject<UTextRenderComponent>(this);Pieces.Add(Label);Label->SetupAttachment(RootComponent);
   Label->SetText(FText::FromString(FString::Printf(TEXT("%c"),int(C))));
   Label->SetHorizontalAlignment(EHTA_Center);Label->SetWorldSize(35);
   FRotator Rot(0,90*J,0);Label->SetRelativeRotation(Rot);Label->SetRelativeLocation(P+Rot.Vector()*31+FVector(0,0,Tall-54));
   Label->RegisterComponent();
  }
 }
 Box({0,0,135},{40,58,122},0x070907,Shade);
 Box({8,0,217},{43,34,51},0x10110e,Shade);
 for(int J:{-1,1}){
  Box({0,17.*J,45},{22,16,90},0x050606,Shade);
  Box({4,37.*J,108},{13,13,158},0x111514,Shade);
  Box({31,8.*J,220},{5,6,4},0xff3711,Shade);
 }
 Glow({47,0,222},FLinearColor::Red,160,450,Shade);
 Shade->SetVisibility(false,true);
}
FString AZeroPawn::Line()const{
 if(S.hidden)return TEXT("E   Выйти из укрытия");
 switch(S.map[S.nearItem()]){
 case 'H':return TEXT("E   Спрятаться");
 case 'K':return TEXT("E   Взять карту");
 case 'N':return TEXT("E   Читать журнал");
 case 'B':return TEXT("E   Запасная батарея");
 case 'C':return TEXT("E   Извлечь запись");
 case 'G':return TEXT("E   Панель генератора");
 case 'X':return TEXT("E   Шлюз");
 default:return TEXT("");
 }
}
void AZeroPawn::Tick(float DeltaSeconds){
 Super::Tick(DeltaSeconds);
 auto* PC=Cast<APlayerController>(GetController());if(!PC)return;
 auto Hit=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
 auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
 int OldLevel=S.chapter,OldStep=S.step,OldPages=S.notes,OldCells=S.spares;
 Screen Prev=S.screen;bool Restart=false;
 if(S.screen==Screen::Title){
  if(Hit(EKeys::Enter)){S.start();Restart=true;}
  else if(HasSave&&Hit(EKeys::C)){S.start(Level,Stage,Pages);Restart=true;}
 }else if(S.screen==Screen::Lost){
  if(Hit(EKeys::Enter)){S.start(Level,Stage,Pages);Restart=true;}
 }else if(S.screen==Screen::Choice){
  if(Hit(EKeys::One))S.finish(false);
  if(Hit(EKeys::Two))S.finish(true);
 }else if(S.screen==Screen::Sent||S.screen==Screen::Sealed){
  if(Hit(EKeys::Enter))S.screen=Screen::Title;
 }else if(S.screen==Screen::Pause){
  if(Hit(EKeys::P)||Hit(EKeys::Escape))S.screen=Screen::Play;
  if(Hit(EKeys::M))S.screen=Screen::Title;
 }else if(S.screen==Screen::Journal){
  if(Hit(EKeys::E)||Hit(EKeys::Escape)||Hit(EKeys::J))S.screen=Screen::Play;
 }else if(S.screen==Screen::Panel){
  FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
  for(int I=0;I<10;I++)if(Hit(Digits[I]))S.digit(I);
  if(Hit(EKeys::BackSpace))S.entry/=10;
  if(Hit(EKeys::Escape)||Hit(EKeys::E))S.screen=Screen::Play;
 }else{
  if(Hit(EKeys::P)||Hit(EKeys::Escape))S.screen=Screen::Pause;
  else if(Hit(EKeys::J))S.screen=Screen::Journal;
  else if(Hit(EKeys::E))S.use();
  else if(!S.hidden){
   if(Hit(EKeys::F)&&S.charge>0)S.lamp=!S.lamp;
   if(Hit(EKeys::R))S.reload();
  }
  float DX,DY;PC->GetInputMouseDelta(DX,DY);
  S.yaw+=DX*.0026+(Held(EKeys::Right)-Held(EKeys::Left))*DeltaSeconds*2;
  Pitch=FMath::Clamp(Pitch+DY*.14f,-76.f,76.f);
  double Dt=FMath::Min(DeltaSeconds,.15f);
  while(Dt>0){double Slice=FMath::Min(Dt,.016);
   S.tick(Slice,Held(EKeys::W)-Held(EKeys::S),Held(EKeys::D)-Held(EKeys::A),Held(EKeys::LeftControl),Held(EKeys::LeftShift));Dt-=Slice;}
 }
 if(Restart||OldLevel!=S.chapter){Pitch=0;NextBeat=0;}
 if(Restart||OldLevel!=S.chapter||OldStep!=S.step||OldCells!=S.spares)Build();
 if(Restart||OldLevel!=S.chapter||OldStep!=S.step||OldPages!=S.notes)Save();
 if(Prev!=S.screen||OldStep!=S.step)Tone(S.screen==Screen::Lost?54:430,.27f,.48f);
 if(S.screen==Screen::Play&&S.step>=2&&S.clock>NextBeat){
  float Distance=float((S.p-S.enemy).len());NextBeat=S.clock+FMath::Clamp(Distance*.17f,.32f,2.1f);
  Tone(84,.19f,FMath::Clamp(1.f-Distance/9,.04f,.72f));
 }
 Eye->SetRelativeLocation(WorldAt(S.p)+FVector(0,0,S.quiet?110:164));
 Eye->SetRelativeRotation(FRotator(Pitch,FMath::RadiansToDegrees(S.yaw),0));
 Torch->SetVisibility(S.lamp&&!S.hidden);
 Shade->SetRelativeLocation(WorldAt(S.enemy));
 Shade->SetRelativeRotation((WorldAt(S.p)-WorldAt(S.enemy)).Rotation());
 Shade->SetVisibility(S.step>=2,true);
}
void AZeroHUD::DrawHUD(){
 Super::DrawHUD();
 auto* PC=GetOwningPlayerController();if(!Canvas||!PC)return;
 auto* Z=Cast<AZeroPawn>(PC->GetPawn());if(!Z)return;
 const auto& S=Z->S;
 float W=Canvas->SizeX,H=Canvas->SizeY,U=FMath::Min(W/1280.f,H/720.f);
 FLinearColor Ice(.64f,.91f,.89f),Amber(1,.51f,.14f),White=FLinearColor::White;
 auto T=[&](FString V,float X,float Y,float Scale=1.f,FLinearColor Color=FLinearColor::White){
  DrawText(V,Color,X*W,Y*H,GEngine->GetMediumFont(),Scale*U,false);
 };
 auto Center=[&](FString V,float Y,float Scale,FLinearColor Color){
  float Width,Height;GetTextSize(V,Width,Height,GEngine->GetMediumFont(),Scale*U);
  T(V,.5f-Width/(2*W),Y,Scale,Color);
 };
 if(S.screen==Screen::Play){
  DrawRect(FLinearColor(0,.02,.03,.75),0,0,W,80*U);
  T(FString::Printf(TEXT("ZERO   /   0%d   %s"),S.chapter+1,Chapters[S.chapter]),.025f,.015f,1.25f,Ice);
  const TCHAR* Names[]={TEXT("Найдите карту K"),TEXT("Запустите генератор G"),TEXT("Заберите запись C"),TEXT("Идите к шлюзу X")};
  T(Names[S.step],.025f,.061f,1.18f);
  T(FString::Printf(TEXT("Свет %d%%   R × %d   Бег %d%%"),int(S.charge),S.spares,int(S.breath)),.69f,.035f,1.15f);
  int Start=zero::cell(S.p),Next=S.next(Start,S.find(S.target()));
  Vec Dir=zero::center(Next)-S.p;
  double Angle=std::atan2(Dir.y,Dir.x)-S.yaw;
  float X=W*.5f,Y=H*.061f;
  DrawLine(X,Y,X+float(std::sin(Angle))*23*U,Y-float(std::cos(Angle))*23*U,Amber,3*U);
  DrawRect(Amber,X-3*U,Y-3*U,6*U,6*U);
  DrawRect(White,W*.5f-2,H*.5f-2,4,4);
  if(S.hidden)DrawRect(FLinearColor(0,0,0,.83),0,0,W,H);
  Center(Z->Line(),.67f,1.55f,Ice);
  if(S.alert)Center(TEXT("ЭХО ВИДИТ ВАС"),.18f,1.5f,Amber);
  if(S.timeout>0)Center(UTF8_TO_TCHAR(S.msg.c_str()),.81f,1.25f,White);
  Center(TEXT("E  действие     F  свет     R  батарея     Ctrl  тихо     Shift  бег     J  журнал     P  пауза"),.945f,1,Ice);
  return;
 }
 DrawRect(FLinearColor(.002,.009,.014,.89),0,0,W,H);
 DrawRect(Amber,W*.1f,H*.2f,62*U,4*U);
 T(TEXT("Z E R O    /    2 0 4 1                                       UNDERGROUND RESEARCH"),.1f,.15f,1.06f,Ice);
 auto Header=[&](FString V){T(V,.1f,.28f,3.25f);};
 auto Body=[&](FString V){T(V,.1f,.47f,1.34f,Ice);};
 auto Action=[&](FString V){T(V,.1f,.78f,1.4f,Amber);};
 switch(S.screen){
 case Screen::Title:
  Header(TEXT("PROJECT ZERO"));Body(TEXT("С поверхности пришёл сигнал бедствия. Вы узнали собственный голос."));
  T(TEXT("Соберите пять записей. Следуйте за оранжевым указателем."),.1f,.54f,1.3f);
  T(TEXT("WASD   движение       Мышь   обзор       E   действие"),.1f,.62f,1.2f);
  Action(Z->HasSave?TEXT("ENTER   Новая игра                  C   Продолжить"):TEXT("ENTER   Войти в комплекс"));break;
 case Screen::Pause:Header(TEXT("ПАУЗА"));Body(TEXT("H   укрытие       B   батарея       N   запись персонала"));Action(TEXT("P   Вернуться       M   Главное меню"));break;
 case Screen::Journal:
  Header(TEXT("ЖУРНАЛ СМЕНЫ"));
  for(int I=0;I<5;I++)T((S.notes&(1<<I))?Logs[I]:TEXT("—  Нет данных"),.1f,.425f+.06f*I,1.1f,Ice);
  Action(TEXT("J   Закрыть"));break;
 case Screen::Panel:
  Header(TEXT("ПЕРЕЗАПУСК"));
  Body(FString::Printf(TEXT("Введите в обратном порядке цифры на пломбе      %d   %d   %d"),S.code()%10,S.code()/10%10,S.code()/100));
  T(FString::Printf(TEXT("[ %03d ]"),S.entry),.1f,.59f,2.2f);
  Action(TEXT("0–9   Ввод       Backspace   Стереть       E   Отойти"));break;
 case Screen::Lost:Header(TEXT("СВЯЗЬ ПОТЕРЯНА"));Body(TEXT("Погасите фонарь. За поворотом Эхо потеряет вас из виду."));Action(TEXT("ENTER   С контрольной точки"));break;
 case Screen::Choice:Header(TEXT("ПОСЛЕДНИЙ СИГНАЛ"));Body(TEXT("В кабине пусто. Из динамика звучит ваш голос. «Выпусти меня»."));
  Action(TEXT("1   Запечатать шахту                 2   Передать записи"));break;
 case Screen::Sealed:Header(TEXT("ТИШИНА"));Body(TEXT("Вы оборвали связь. Впервые за пять смен голос замолчал."));
  T(S.notes==31?TEXT("В журнале появилась шестая запись. «Спасибо»."):TEXT("Наверху так и не узнали, кто остался внизу."),.1f,.57f,1.2f);Action(TEXT("ENTER   Главное меню"));break;
 case Screen::Sent:Header(TEXT("РЕТРАНСЛЯЦИЯ"));Body(TEXT("На поверхности приняли пять записей. Шестая уже идёт в прямом эфире."));
  T(TEXT("По всему городу телефоны звонят вашим голосом."),.1f,.57f,1.2f);Action(TEXT("ENTER   Главное меню"));break;
 default:break;
 }
}

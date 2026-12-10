// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Scene value validation, protected examples and strict JSON serialization.
#include "BoingSceneDefinition.h"

#include "Dom/JsonObject.h"

namespace
{
/** Use comparisons that reject NaN and infinity on either boundary. */
bool InRange(double Value, double Minimum, double Maximum)
{
    return Value >= Minimum && Value <= Maximum;
}

/** Validate each axis independently to reject any single nonfinite component. */
bool InRange(const FVector& Value, double Minimum, double Maximum)
{
    return InRange(Value.X, Minimum, Maximum) && InRange(Value.Y, Minimum, Maximum)
        && InRange(Value.Z, Minimum, Maximum);
}

/** Check the linear color channels before handing them to a component or material. */
bool IsValidColor(const FLinearColor& Color)
{
    return InRange(Color.R, 0, 1) && InRange(Color.G, 0, 1)
        && InRange(Color.B, 0, 1) && InRange(Color.A, 0, 1);
}

/** Validate a display name without normalizing or losing the entered case. */
bool IsValidName(const FString& Value)
{
    if (Value.IsEmpty() || Value.Len() > 80 || !Value.Equals(Value.TrimStartAndEnd(), ESearchCase::CaseSensitive))
        return false;
    for (const TCHAR Character : Value)
        if (Character < 32 || Character == 127) return false;
    return true;
}

/** An empty reference uses the embedded value. Named targets are resolved by the library. */
bool IsValidReference(const FString& Value)
{
    if (Value.IsEmpty()) return true;
    if (Value.StartsWith(TEXT("factory:"), ESearchCase::CaseSensitive))
    {
        if (Value.Len() < 9 || Value.Len() > 80) return false;
        for (int32 Index = 8; Index < Value.Len(); ++Index)
        {
            const TCHAR Character = Value[Index];
            if (!((Character >= TEXT('a') && Character <= TEXT('z'))
                || (Character >= TEXT('0') && Character <= TEXT('9')) || Character == TEXT('-'))) return false;
        }
        return true;
    }
    FGuid Guid;
    return Value.Equals(Value.ToLower(), ESearchCase::CaseSensitive)
        && FGuid::ParseExact(Value, EGuidFormats::Digits, Guid) && Guid.IsValid();
}

/** Resolve only canonical factory IDs, since FString array membership is case insensitive. */
int32 FactoryIndex(const FString& Category, const FString& Id)
{
    return Boing::SceneDefinitions::FactoryIds(Category).IndexOfByPredicate([&Id](const FString& Known)
    {
        return Id.Equals(Known, ESearchCase::CaseSensitive);
    });
}

/** Construct a local light with its common placement and photometry. */
FBoingLight LocalLight(int32 Id, const TCHAR* Name, EBoingLightType Type, const FVector& Position,
    const FVector& Angles, const FLinearColor& Color, float Intensity, bool bCastShadows)
{
    FBoingLight Result;
    Result.Id = Id;
    Result.Name = Name;
    Result.Type = Type;
    Result.Position = Position;
    Result.Angles = Angles;
    Result.Color = Color;
    Result.Intensity = Intensity;
    Result.bCastShadows = bCastShadows;
    return Result;
}

/** Construct an array of JSON numbers without unit or color conversion. */
TArray<TSharedPtr<FJsonValue>> Components(std::initializer_list<double> Values)
{
    TArray<TSharedPtr<FJsonValue>> Result;
    for (const double Value : Values) Result.Add(MakeShared<FJsonValueNumber>(Value));
    return Result;
}

/** Read a JSON field only when its native type matches. */
TSharedPtr<FJsonValue> Field(const FJsonObject& Node, const TCHAR* Key, EJson Type)
{
    const auto Result = Node.TryGetField(Key);
    return Result && Result->Type == Type ? Result : nullptr;
}

/** Read exactly the requested number of finite numeric coordinates. */
bool ReadComponents(const FJsonObject& Node, const TCHAR* Key, TArrayView<double> Result)
{
    const auto FieldValue = Field(Node, Key, EJson::Array);
    const TArray<TSharedPtr<FJsonValue>>* Values;
    if (!FieldValue || !FieldValue->TryGetArray(Values) || Values->Num() != Result.Num()) return false;
    for (int32 Index = 0; Index < Result.Num(); ++Index)
    {
        const auto& Item = (*Values)[Index];
        if (!Item || Item->Type != EJson::Number || !Item->TryGetNumber(Result[Index])
            || !FMath::IsFinite(Result[Index])) return false;
    }
    return true;
}

/** Read a three-axis position, size or rotation. */
bool ReadVector(const FJsonObject& Node, const TCHAR* Key, FVector& Result)
{
    double Values[3];
    if (!ReadComponents(Node, Key, MakeArrayView(Values))) return false;
    Result = FVector(Values[0], Values[1], Values[2]);
    return true;
}

/** Read a color explicitly as linear RGBA and validate before narrowing. */
bool ReadColor(const FJsonObject& Node, const TCHAR* Key, FLinearColor& Result)
{
    double Values[4];
    if (!ReadComponents(Node, Key, MakeArrayView(Values))) return false;
    for (const double Value : Values)
        if (!InRange(Value, 0, 1)) return false;
    Result = FLinearColor(static_cast<float>(Values[0]), static_cast<float>(Values[1]),
        static_cast<float>(Values[2]), static_cast<float>(Values[3]));
    return true;
}

/** Write a linear RGBA value independent of the display color space. */
void SetColor(FJsonObject& Node, const TCHAR* Key, const FLinearColor& Color)
{
    Node.SetArrayField(Key, Components({Color.R, Color.G, Color.B, Color.A}));
}

/** Read a boolean without accepting numeric or text alternatives. */
bool ReadBool(const FJsonObject& Node, const TCHAR* Key, bool& Result)
{
    const auto Value = Field(Node, Key, EJson::Boolean);
    return Value && Value->TryGetBool(Result);
}

/** Read a string without accepting a number converted to text. */
bool ReadString(const FJsonObject& Node, const TCHAR* Key, FString& Result)
{
    const auto Value = Field(Node, Key, EJson::String);
    return Value && Value->TryGetString(Result);
}

/** Read an exact, bounded integer identifier or enum before narrowing. */
bool ReadInteger(const FJsonObject& Node, const TCHAR* Key, int32 Maximum, int32& Result)
{
    const auto Value = Field(Node, Key, EJson::Number);
    double Number;
    if (!Value || !Value->TryGetNumber(Number) || !InRange(Number, 0, Maximum)
        || Number != FMath::FloorToDouble(Number)) return false;
    Result = static_cast<int32>(Number);
    return true;
}

/** Read a nonnegative scalar without allowing underflow to hide invalid negative input. */
bool ReadScalar(const FJsonObject& Node, const TCHAR* Key, float& Result)
{
    const auto Value = Field(Node, Key, EJson::Number);
    double Number;
    if (!Value || !Value->TryGetNumber(Number) || !InRange(Number, 0, TNumericLimits<float>::Max())) return false;
    Result = static_cast<float>(Number);
    return true;
}

/** Encode all light controls so switching type does not replace parallel settings. */
TSharedRef<FJsonObject> EncodeLight(const FBoingLight& Light)
{
    const auto Node = MakeShared<FJsonObject>();
    Node->SetNumberField(TEXT("id"), Light.Id);
    Node->SetStringField(TEXT("name"), Light.Name);
    Node->SetNumberField(TEXT("type"), static_cast<uint8>(Light.Type));
    Node->SetBoolField(TEXT("enabled"), Light.bEnabled);
    Node->SetBoolField(TEXT("cast_shadows"), Light.bCastShadows);
    Node->SetArrayField(TEXT("position_cm"), Components({Light.Position.X, Light.Position.Y, Light.Position.Z}));
    Node->SetArrayField(TEXT("orientation_deg"), Components({Light.Angles.X, Light.Angles.Y, Light.Angles.Z}));
    SetColor(*Node, TEXT("color"), Light.Color);
    Node->SetBoolField(TEXT("use_temperature"), Light.bUseTemperature);
    Node->SetNumberField(TEXT("temperature_k"), Light.Temperature);
    Node->SetNumberField(TEXT("intensity"), Light.Intensity);
    Node->SetNumberField(TEXT("attenuation_radius_cm"), Light.AttenuationRadius);
    Node->SetNumberField(TEXT("source_radius_cm"), Light.SourceRadius);
    Node->SetNumberField(TEXT("source_width_cm"), Light.SourceWidth);
    Node->SetNumberField(TEXT("source_height_cm"), Light.SourceHeight);
    Node->SetNumberField(TEXT("inner_cone_deg"), Light.InnerConeAngle);
    Node->SetNumberField(TEXT("outer_cone_deg"), Light.OuterConeAngle);
    return Node;
}

/** Read one complete light without accepting omitted or unknown controls. */
bool DecodeLight(const FJsonObject& Node, FBoingLight& Light)
{
    int32 Type;
    if (Node.Values.Num() != 17 || !ReadInteger(Node, TEXT("id"), MAX_int32, Light.Id)
        || !ReadString(Node, TEXT("name"), Light.Name)
        || !ReadInteger(Node, TEXT("type"), static_cast<int32>(EBoingLightType::Sky), Type)
        || !ReadBool(Node, TEXT("enabled"), Light.bEnabled) || !ReadBool(Node, TEXT("cast_shadows"), Light.bCastShadows)
        || !ReadVector(Node, TEXT("position_cm"), Light.Position) || !ReadVector(Node, TEXT("orientation_deg"), Light.Angles)
        || !ReadColor(Node, TEXT("color"), Light.Color) || !ReadBool(Node, TEXT("use_temperature"), Light.bUseTemperature)
        || !ReadScalar(Node, TEXT("temperature_k"), Light.Temperature)
        || !ReadScalar(Node, TEXT("intensity"), Light.Intensity)
        || !ReadScalar(Node, TEXT("attenuation_radius_cm"), Light.AttenuationRadius)
        || !ReadScalar(Node, TEXT("source_radius_cm"), Light.SourceRadius)
        || !ReadScalar(Node, TEXT("source_width_cm"), Light.SourceWidth)
        || !ReadScalar(Node, TEXT("source_height_cm"), Light.SourceHeight)
        || !ReadScalar(Node, TEXT("inner_cone_deg"), Light.InnerConeAngle)
        || !ReadScalar(Node, TEXT("outer_cone_deg"), Light.OuterConeAngle)) return false;
    Light.Type = static_cast<EBoingLightType>(Type);
    return Light.IsValid();
}
}

bool FBoingRoomMaterial::IsValid() const
{
    return Pattern <= EBoingRoomPattern::Solid && InRange(CellSize.X, 5, 5000) && InRange(CellSize.Y, 5, 5000)
        && IsValidColor(Primary) && IsValidColor(Secondary) && IsValidColor(GridColor)
        && InRange(GridSpacing, 5, 5000) && InRange(GridWidth, 0.01f, GridSpacing / 2.0)
        && InRange(Metallic, 0, 1) && InRange(Roughness, 0, 1)
        && InRange(Specular, 0, 1) && InRange(Reflection, 0, 1);
}

bool FBoingRoomMaterial::IsSecondaryCell(const FVector2D& Position) const
{
    if (Pattern != EBoingRoomPattern::Checkerboard) return false;
    const double U = FMath::FloorToDouble(Position.X / CellSize.X);
    const double V = FMath::FloorToDouble(Position.Y / CellSize.Y);
    return FMath::Abs(FMath::Fmod(U + V, 2.0)) == 1.0;
}

bool FBoingRoomDefinition::IsValid() const
{
    if (!InRange(Size, MinimumSize, MaximumSize) || Materials.Num() != SurfaceCount
        || !IsValidReference(RecommendedBallSet)) return false;
    for (const auto& Material : Materials)
        if (!IsValidReference(Material)) return false;
    return true;
}

bool FBoingRoomDefinition::operator==(const FBoingRoomDefinition& Other) const
{
    if (Size != Other.Size || Materials.Num() != Other.Materials.Num()
        || !RecommendedBallSet.Equals(Other.RecommendedBallSet, ESearchCase::CaseSensitive)) return false;
    for (int32 Index = 0; Index < Materials.Num(); ++Index)
        if (!Materials[Index].Equals(Other.Materials[Index], ESearchCase::CaseSensitive)) return false;
    return true;
}

bool FBoingLight::IsValid() const
{
    return Id > 0 && IsValidName(Name) && Type <= EBoingLightType::Sky
        && InRange(Position, -20000, 20000) && InRange(Angles, -360, 360) && IsValidColor(Color)
        && InRange(Temperature, 1000, 15000) && InRange(Intensity, 0, Type == EBoingLightType::Sky ? 20 : 100000)
        && InRange(AttenuationRadius, 1, 15000) && InRange(SourceRadius, 0, 2500)
        && InRange(SourceWidth, 1, 5000) && InRange(SourceHeight, 1, 5000)
        && InRange(OuterConeAngle, 1, 89) && InRange(InnerConeAngle, 0, OuterConeAngle);
}

bool FBoingLight::operator==(const FBoingLight& Other) const
{
    return Id == Other.Id && Name.Equals(Other.Name, ESearchCase::CaseSensitive) && Type == Other.Type
        && bEnabled == Other.bEnabled && bCastShadows == Other.bCastShadows && Position == Other.Position
        && Angles == Other.Angles && Color == Other.Color && bUseTemperature == Other.bUseTemperature
        && Temperature == Other.Temperature && Intensity == Other.Intensity
        && AttenuationRadius == Other.AttenuationRadius && SourceRadius == Other.SourceRadius
        && SourceWidth == Other.SourceWidth && SourceHeight == Other.SourceHeight
        && InnerConeAngle == Other.InnerConeAngle && OuterConeAngle == Other.OuterConeAngle;
}

bool FBoingLighting::IsValid() const
{
    if (bAuthored) return Lights.IsEmpty();
    if (Lights.Num() > MaxLights) return false;
    TSet<int32> Ids;
    bool bHasSky = false;
    for (const auto& Light : Lights)
    {
        if (!Light.IsValid() || Ids.Contains(Light.Id)) return false;
        Ids.Add(Light.Id);
        if (Light.Type == EBoingLightType::Sky)
        {
            if (bHasSky) return false;
            bHasSky = true;
        }
    }
    return true;
}

FVector2D Boing::SceneDefinitions::SurfaceCoordinates(EBoingSurface Surface, const FVector& Position)
{
    switch (Surface)
    {
    case EBoingSurface::Back: return FVector2D(Position.X, Position.Z);
    case EBoingSurface::Left:
    case EBoingSurface::Right: return FVector2D(Position.Y, Position.Z);
    default: return FVector2D(Position.X, Position.Y);
    }
}

const TArray<FString>& Boing::SceneDefinitions::FactoryIds(const FString& Category)
{
    static const TArray<FString> Rooms{TEXT("factory:room"), TEXT("factory:checkered-room"),
        TEXT("factory:black-white-room"), TEXT("factory:solid-room"), TEXT("factory:reflective-room")};
    static const TArray<FString> Materials{TEXT("factory:room-material"), TEXT("factory:red-white-room-material"),
        TEXT("factory:black-white-room-material"), TEXT("factory:solid-room-material")};
    static const TArray<FString> Lighting{TEXT("factory:lighting"), TEXT("factory:festive-lighting"),
        TEXT("factory:studio-lighting")};
    static const TArray<FString> Empty;
    if (Category == TEXT("room")) return Rooms;
    if (Category == TEXT("room-material")) return Materials;
    if (Category == TEXT("lighting")) return Lighting;
    return Empty;
}

bool Boing::SceneDefinitions::FactoryRoom(const FString& Id, FString& Name, FBoingRoomDefinition& Value)
{
    const int32 Index = FactoryIndex(TEXT("room"), Id);
    if (Index == INDEX_NONE) return false;
    static const TCHAR* Names[]{TEXT("Factory Original"), TEXT("Red and White Checks"), TEXT("Black and White Checks"),
        TEXT("Solid Color"), TEXT("Reflective Studio")};
    Name = Names[Index];
    Value = {};
    if (Index == 0) return true;
    if (Index < 4)
    {
        Value.Materials.Init(FactoryIds(TEXT("room-material"))[Index], SurfaceCount);
    }
    else
    {
        Value.Size = FVector(1500, 1450, 1320);
        Value.Materials.Init(TEXT("factory:solid-room-material"), SurfaceCount);
        Value.Materials[static_cast<int32>(EBoingSurface::Floor)].Reset();
        Value.RecommendedBallSet = TEXT("factory:metallic-set");
    }
    return true;
}

bool Boing::SceneDefinitions::FactoryRoomOverrides(const FString& Id, TArray<FBoingRoomMaterial>& Surfaces)
{
    const int32 Index = FactoryIndex(TEXT("room"), Id);
    if (Index == INDEX_NONE) return false;
    Surfaces.Init(FBoingRoomMaterial{}, SurfaceCount);
    if (Id.Equals(TEXT("factory:reflective-room"), ESearchCase::CaseSensitive))
    {
        auto& Floor = Surfaces[static_cast<int32>(EBoingSurface::Floor)];
        Floor.Primary = FLinearColor(0.28f, 0.34f, 0.43f);
        Floor.GridColor = FLinearColor(0.04f, 0.07f, 0.12f);
        Floor.Metallic = 0.70f;
        Floor.Roughness = 0.18f;
        Floor.Specular = 0.62f;
        Floor.Reflection = 0.85f;
    }
    return true;
}

bool Boing::SceneDefinitions::FactoryMaterial(const FString& Id, FString& Name, FBoingRoomMaterial& Value)
{
    const int32 Index = FactoryIndex(TEXT("room-material"), Id);
    if (Index == INDEX_NONE) return false;
    static const TCHAR* Names[]{TEXT("Original Grid"), TEXT("Red and White Checks"), TEXT("Black and White Checks"),
        TEXT("Solid Color")};
    Name = Names[Index];
    Value = {};
    if (Index == 0) return true;
    if (Index == 3)
    {
        Value.Pattern = EBoingRoomPattern::Solid;
        Value.Primary = FLinearColor(0.18f, 0.23f, 0.32f);
        Value.Roughness = 0.68f;
        Value.Specular = 0.28f;
        return true;
    }
    Value.Pattern = EBoingRoomPattern::Checkerboard;
    Value.CellSize = FVector2D(121.92, 121.92);
    Value.Primary = Index == 1 ? FLinearColor(0.48f, 0.019f, 0.025f) : FLinearColor(0.018f, 0.021f, 0.025f);
    Value.Secondary = FLinearColor(0.85f, 0.85f, 0.82f);
    Value.Roughness = 0.72f;
    Value.Specular = 0.22f;
    return true;
}

bool Boing::SceneDefinitions::FactoryLighting(const FString& Id, FString& Name, FBoingLighting& Value)
{
    const int32 Index = FactoryIndex(TEXT("lighting"), Id);
    if (Index == INDEX_NONE) return false;
    static const TCHAR* Names[]{TEXT("Factory Original"), TEXT("Festive"), TEXT("Studio")};
    Name = Names[Index];
    Value = {};
    if (Index == 0) return true;
    Value.bAuthored = false;
    if (Index == 1)
    {
        Value.Lights = {
            LocalLight(1, TEXT("Warm key"), EBoingLightType::Rect, {0, -500, 1050}, {-34, 90, 0},
                {1.0f, 0.77f, 0.53f}, 6700, true),
            LocalLight(2, TEXT("Red rim"), EBoingLightType::Point, {-430, 300, 660}, {},
                {1.0f, 0.035f, 0.075f}, 3400, false),
            LocalLight(3, TEXT("Green rim"), EBoingLightType::Point, {430, 280, 860}, {},
                {0.035f, 1.0f, 0.20f}, 3100, false)
        };
    }
    else
    {
        Value.Lights = {
            LocalLight(1, TEXT("Key"), EBoingLightType::Rect, {-310, -460, 1070}, {-30, 60, 0},
                FLinearColor::White, 7200, true),
            LocalLight(2, TEXT("Fill"), EBoingLightType::Rect, {350, -410, 830}, {-20, 125, 0},
                {0.77f, 0.88f, 1.0f}, 4200, false),
            LocalLight(3, TEXT("Rim"), EBoingLightType::Spot, {0, 360, 1070}, {-50, -90, 0},
                FLinearColor::White, 3600, false)
        };
        Value.Lights[0].SourceWidth = 600;
        Value.Lights[0].SourceHeight = 500;
        Value.Lights[1].SourceWidth = 550;
        Value.Lights[1].SourceHeight = 500;
    }
    return true;
}

TSharedRef<FJsonObject> Boing::SceneDefinitions::EncodeRoom(const FBoingRoomDefinition& Value)
{
    const auto Node = MakeShared<FJsonObject>();
    Node->SetArrayField(TEXT("size_cm"), Components({Value.Size.X, Value.Size.Y, Value.Size.Z}));
    TArray<TSharedPtr<FJsonValue>> Materials;
    for (const auto& Id : Value.Materials) Materials.Add(MakeShared<FJsonValueString>(Id));
    Node->SetArrayField(TEXT("materials"), MoveTemp(Materials));
    Node->SetStringField(TEXT("recommended_ball_set"), Value.RecommendedBallSet);
    return Node;
}

TSharedRef<FJsonObject> Boing::SceneDefinitions::EncodeRoomMaterial(const FBoingRoomMaterial& Value)
{
    const auto Node = MakeShared<FJsonObject>();
    Node->SetNumberField(TEXT("pattern"), static_cast<uint8>(Value.Pattern));
    Node->SetArrayField(TEXT("cell_size_cm"), Components({Value.CellSize.X, Value.CellSize.Y}));
    SetColor(*Node, TEXT("primary"), Value.Primary);
    SetColor(*Node, TEXT("secondary"), Value.Secondary);
    SetColor(*Node, TEXT("grid_color"), Value.GridColor);
    Node->SetNumberField(TEXT("grid_spacing_cm"), Value.GridSpacing);
    Node->SetNumberField(TEXT("grid_width_cm"), Value.GridWidth);
    Node->SetBoolField(TEXT("grid_overlay"), Value.bGridOverlay);
    Node->SetNumberField(TEXT("metallic"), Value.Metallic);
    Node->SetNumberField(TEXT("roughness"), Value.Roughness);
    Node->SetNumberField(TEXT("specular"), Value.Specular);
    Node->SetNumberField(TEXT("reflection"), Value.Reflection);
    return Node;
}

TSharedRef<FJsonObject> Boing::SceneDefinitions::EncodeLighting(const FBoingLighting& Value)
{
    const auto Node = MakeShared<FJsonObject>();
    Node->SetBoolField(TEXT("authored"), Value.bAuthored);
    TArray<TSharedPtr<FJsonValue>> Lights;
    for (const auto& Light : Value.Lights) Lights.Add(MakeShared<FJsonValueObject>(EncodeLight(Light)));
    Node->SetArrayField(TEXT("lights"), MoveTemp(Lights));
    return Node;
}

bool Boing::SceneDefinitions::DecodeRoom(const FJsonObject& Node, FBoingRoomDefinition& Value)
{
    FBoingRoomDefinition Read;
    const TArray<TSharedPtr<FJsonValue>>* Materials;
    if (Node.Values.Num() != 3 || !ReadVector(Node, TEXT("size_cm"), Read.Size)
        || !ReadString(Node, TEXT("recommended_ball_set"), Read.RecommendedBallSet)
        || !Node.TryGetArrayField(TEXT("materials"), Materials) || Materials->Num() != SurfaceCount) return false;
    for (int32 Index = 0; Index < SurfaceCount; ++Index)
    {
        const auto& Item = (*Materials)[Index];
        if (!Item || Item->Type != EJson::String || !Item->TryGetString(Read.Materials[Index])) return false;
    }
    if (!Read.IsValid()) return false;
    Value = MoveTemp(Read);
    return true;
}

bool Boing::SceneDefinitions::DecodeRoomMaterial(const FJsonObject& Node, FBoingRoomMaterial& Value)
{
    FBoingRoomMaterial Read;
    int32 Pattern;
    double Cell[2];
    if (Node.Values.Num() != 12
        || !ReadInteger(Node, TEXT("pattern"), static_cast<int32>(EBoingRoomPattern::Solid), Pattern)
        || !ReadComponents(Node, TEXT("cell_size_cm"), MakeArrayView(Cell))
        || !ReadColor(Node, TEXT("primary"), Read.Primary) || !ReadColor(Node, TEXT("secondary"), Read.Secondary)
        || !ReadColor(Node, TEXT("grid_color"), Read.GridColor)
        || !ReadScalar(Node, TEXT("grid_spacing_cm"), Read.GridSpacing)
        || !ReadScalar(Node, TEXT("grid_width_cm"), Read.GridWidth)
        || !ReadBool(Node, TEXT("grid_overlay"), Read.bGridOverlay)
        || !ReadScalar(Node, TEXT("metallic"), Read.Metallic) || !ReadScalar(Node, TEXT("roughness"), Read.Roughness)
        || !ReadScalar(Node, TEXT("specular"), Read.Specular) || !ReadScalar(Node, TEXT("reflection"), Read.Reflection))
        return false;
    Read.Pattern = static_cast<EBoingRoomPattern>(Pattern);
    Read.CellSize = FVector2D(Cell[0], Cell[1]);
    if (!Read.IsValid()) return false;
    Value = Read;
    return true;
}

bool Boing::SceneDefinitions::DecodeLighting(const FJsonObject& Node, FBoingLighting& Value)
{
    FBoingLighting Read;
    const TArray<TSharedPtr<FJsonValue>>* Lights;
    if (Node.Values.Num() != 2 || !ReadBool(Node, TEXT("authored"), Read.bAuthored)
        || !Node.TryGetArrayField(TEXT("lights"), Lights) || Lights->Num() > FBoingLighting::MaxLights) return false;
    for (const auto& Item : *Lights)
    {
        if (!Item || Item->Type != EJson::Object || !DecodeLight(*Item->AsObject(), Read.Lights.AddDefaulted_GetRef()))
            return false;
    }
    if (!Read.IsValid()) return false;
    Value = MoveTemp(Read);
    return true;
}

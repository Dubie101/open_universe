#include "OUSurveyHUD.h"

#include "OUSurveyGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

#ifdef DrawText
#undef DrawText
#endif

void AOUSurveyHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas)
    {
        return;
    }

    AOUSurveyGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOUSurveyGameMode>() : nullptr;
    UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
    UFont* Small = GEngine ? GEngine->GetSmallFont() : nullptr;
    if (!Font)
    {
        Font = Small;
    }
    if (!Small)
    {
        Small = Font;
    }
    if (!Font)
    {
        return;
    }

    const float Width = Canvas->SizeX;
    const float Height = Canvas->SizeY;
    const float SpeechWidth = FMath::Clamp(Width - 300.f, 280.f, 640.f);

    DrawPanel(20.f, 18.f, SpeechWidth, 248.f, FLinearColor(0.03f, 0.04f, 0.035f, 0.82f));
    DrawText(TEXT("FIELD SURVEY"), FLinearColor(0.86f, 0.84f, 0.7f), 36.f, 30.f, Small, 1.f, false);
    DrawText(TEXT("record, not a score"), FLinearColor(0.62f, 0.7f, 0.6f), 168.f, 30.f, Small, 1.f, false);

    const FString Kind = Mode ? Mode->GetCurrentSpeechKind() : FString();
    const FLinearColor KindColor = ColorForKind(Kind);
    DrawRect(KindColor, 28.f, 56.f, 6.f, 150.f);
    DrawText(Kind.IsEmpty() ? TEXT("Iona") : Kind, KindColor, 42.f, 54.f, Font, 1.f, false);
    const FString Speech = Mode ? Mode->GetCurrentSpeechText() : TEXT("Survey session is not open.");
    DrawWrapped(Small, Speech, 42.f, 82.f, SpeechWidth - 36.f, FLinearColor(0.93f, 0.94f, 0.9f), 1.f, 8);
    DrawText(Mode ? Mode->GetSpeechProgress() : FString(), FLinearColor(0.62f, 0.66f, 0.6f), 42.f, 236.f, Small, 1.f, false);

    DrawPanel(20.f, 276.f, 430.f, 250.f, FLinearColor(0.025f, 0.03f, 0.04f, 0.74f));
    DrawText(TEXT("SESSION"), FLinearColor(0.58f, 0.74f, 0.66f), 36.f, 288.f, Small, 1.f, false);
    DrawWrapped(Small, Mode ? Mode->GetStatusText() : TEXT("Session not open."), 36.f, 312.f, 398.f, FLinearColor(0.84f, 0.88f, 0.84f), 1.f, 12);

    FOUVitalsSnapshot Vitals;
    if (Mode)
    {
        Mode->GetVitalsSnapshot(Vitals);
    }
    else
    {
        Vitals.HudLine = TEXT("VITALS unavailable");
        Vitals.Status = TEXT("Unknown");
        Vitals.Fraction = 0.f;
    }
    const float VitalsY = 536.f;
    DrawPanel(20.f, VitalsY, 430.f, 86.f, FLinearColor(0.04f, 0.03f, 0.025f, 0.8f));
    DrawText(TEXT("FIELD VITALS"), FLinearColor(0.82f, 0.7f, 0.5f), 36.f, VitalsY + 8.f, Small, 1.f, false);
    DrawText(TEXT("sim readiness, not medical"), FLinearColor(0.58f, 0.55f, 0.48f), 160.f, VitalsY + 8.f, Small, 1.f, false);
    DrawText(Vitals.HudLine, FLinearColor(0.92f, 0.9f, 0.82f), 36.f, VitalsY + 26.f, Small, 1.f, false);
    const FString EnvLine = Vitals.Environment.IsEmpty()
        ? FString(TEXT("ENV Clear"))
        : FString::Printf(TEXT("ENV %s"), *Vitals.Environment);
    const FLinearColor EnvColor = Vitals.bHazardActive
        ? FLinearColor(0.82f, 0.52f, 0.28f)
        : FLinearColor(0.58f, 0.55f, 0.48f);
    DrawText(EnvLine, EnvColor, 36.f, VitalsY + 42.f, Small, 0.9f, false);
    const float BarX = 36.f;
    const float BarY = VitalsY + 60.f;
    const float BarW = 280.f;
    const float BarH = 10.f;
    DrawRect(FLinearColor(0.12f, 0.12f, 0.1f, 0.95f), BarX, BarY, BarW, BarH);
    FLinearColor Fill(0.32f, 0.62f, 0.4f, 0.95f);
    if (Vitals.Fraction <= 0.2f || Vitals.bDowned)
    {
        Fill = FLinearColor(0.72f, 0.28f, 0.22f, 0.95f);
    }
    else if (Vitals.Fraction <= 0.5f || Vitals.bHazardActive)
    {
        Fill = FLinearColor(0.78f, 0.58f, 0.22f, 0.95f);
    }
    DrawRect(Fill, BarX, BarY, BarW * FMath::Clamp(Vitals.Fraction, 0.f, 1.f), BarH);
    DrawText(TEXT("Y field kit"), FLinearColor(0.7f, 0.72f, 0.64f), 330.f, VitalsY + 56.f, Small, 0.85f, false);

    FOUFlightSnapshot Flight;
    if (Mode)
    {
        Mode->GetFlightSnapshot(Flight);
    }
    else
    {
        Flight.HudLine = TEXT("FLIGHT unavailable");
        Flight.Mode = TEXT("Docked");
        Flight.Band = TEXT("Surface");
    }
    const float FlightY = VitalsY + 96.f;
    DrawPanel(20.f, FlightY, 430.f, 104.f, Flight.bPiloting
        ? FLinearColor(0.03f, 0.05f, 0.08f, 0.86f)
        : FLinearColor(0.03f, 0.035f, 0.045f, 0.78f));
    DrawText(TEXT("SURVEY FLIGHT"), FLinearColor(0.62f, 0.78f, 0.9f), 36.f, FlightY + 8.f, Small, 1.f, false);
    DrawText(TEXT("transit labels, not orbital mech"), FLinearColor(0.55f, 0.6f, 0.66f), 168.f, FlightY + 8.f, Small, 1.f, false);
    DrawText(Flight.HudLine, FLinearColor(0.9f, 0.92f, 0.94f), 36.f, FlightY + 28.f, Small, 1.f, false);
    const FString FlightHint = Flight.bPiloting
        ? TEXT("WASD thrust  Space/Ctrl vertical  Shift boost  L disembark near surface")
        : TEXT("L board craft near pad");
    DrawText(FlightHint, FLinearColor(0.62f, 0.68f, 0.74f), 36.f, FlightY + 46.f, Small, 0.85f, false);
    const float PropX = 36.f;
    const float PropY = FlightY + 68.f;
    const float PropW = 280.f;
    const float PropH = 10.f;
    DrawRect(FLinearColor(0.1f, 0.12f, 0.14f, 0.95f), PropX, PropY, PropW, PropH);
    FLinearColor PropFill(0.28f, 0.55f, 0.72f, 0.95f);
    if (Flight.PropellantFraction <= 0.2f)
    {
        PropFill = FLinearColor(0.72f, 0.36f, 0.22f, 0.95f);
    }
    else if (Flight.bBoosting)
    {
        PropFill = FLinearColor(0.55f, 0.72f, 0.9f, 0.95f);
    }
    DrawRect(PropFill, PropX, PropY, PropW * FMath::Clamp(Flight.PropellantFraction, 0.f, 1.f), PropH);
    DrawText(TEXT("PROP"), FLinearColor(0.7f, 0.76f, 0.82f), 330.f, FlightY + 64.f, Small, 0.85f, false);
    if (Flight.bPiloting)
    {
        DrawText(
            FString::Printf(TEXT("ATM %.0f%%  thrust eff %.0f%%"), Flight.AtmosphereDensityRatio * 100.f, Flight.ThrustEffectiveness * 100.f),
            FLinearColor(0.58f, 0.7f, 0.78f),
            36.f,
            FlightY + 80.f,
            Small,
            0.8f,
            false);
    }

    FOUInteractionPrompt Prompt;
    if (Mode)
    {
        Mode->GetInteractionPrompt(Prompt);
    }
    else
    {
        Prompt.Banner = TEXT("INTERACT");
        Prompt.Primary = TEXT("Survey session is not open.");
        Prompt.Focus = TEXT("Focus: unavailable");
        Prompt.Hints = TEXT("WASD move");
    }

    const float InteractHeight = Prompt.bShowAuthorizeKeys ? 148.f : 128.f;
    const float InteractY = Height - InteractHeight - 12.f;

    FOUSamplingSnapshot Sampling;
    if (Mode)
    {
        Mode->GetSamplingSnapshot(Sampling);
    }
    else
    {
        Sampling.HudLine = TEXT("SAMPLE unavailable");
    }
    const float SampleY = FlightY + 116.f;
    DrawPanel(20.f, SampleY, 430.f, 54.f, FLinearColor(0.03f, 0.04f, 0.05f, 0.8f));
    DrawText(TEXT("SURVEY SAMPLING"), FLinearColor(0.72f, 0.78f, 0.66f), 36.f, SampleY + 8.f, Small, 1.f, false);
    DrawText(TEXT("fidelity labels, not sensors"), FLinearColor(0.55f, 0.6f, 0.56f), 168.f, SampleY + 8.f, Small, 1.f, false);
    DrawText(Sampling.HudLine, FLinearColor(0.88f, 0.9f, 0.84f), 36.f, SampleY + 28.f, Small, 1.f, false);

    const float PhysicsPanelH = 48.f;
    const float PhysicsY = SampleY + 62.f;
    const bool bShowPhysics = PhysicsY + PhysicsPanelH + 8.f <= InteractY;
    if (bShowPhysics)
    {
        DrawPanel(20.f, PhysicsY, 430.f, PhysicsPanelH, FLinearColor(0.03f, 0.04f, 0.05f, 0.8f));
        DrawText(TEXT("SI PHYSICS"), FLinearColor(0.78f, 0.74f, 0.58f), 36.f, PhysicsY + 6.f, Small, 1.f, false);
        DrawText(TEXT("g / ISA / soil / SI, not a lab"), FLinearColor(0.55f, 0.54f, 0.48f), 140.f, PhysicsY + 6.f, Small, 1.f, false);
        DrawText(Mode ? Mode->GetPhysicsHudLine() : FString(TEXT("PHYS unavailable")), FLinearColor(0.9f, 0.88f, 0.78f), 36.f, PhysicsY + 26.f, Small, 0.9f, false);
    }

    // SIM CORE panel only when it clears the bottom interaction strip (short viewports skip it;
    // SESSION status + ou.ShowSim still expose telemetry).
    FOUSimSnapshot Sim;
    if (Mode)
    {
        Mode->GetSimSnapshot(Sim);
    }
    else
    {
        Sim.HudLine = TEXT("SIM unavailable");
    }
    const float SimPanelH = 48.f;
    const float SimY = bShowPhysics ? PhysicsY + 56.f : SampleY + 62.f;
    if (SimY + SimPanelH + 8.f <= InteractY)
    {
        DrawPanel(20.f, SimY, 430.f, SimPanelH, FLinearColor(0.025f, 0.035f, 0.045f, 0.8f));
        DrawText(TEXT("SIM CORE"), FLinearColor(0.66f, 0.78f, 0.86f), 36.f, SimY + 6.f, Small, 1.f, false);
        DrawText(TEXT("packaged telemetry, not finished product"), FLinearColor(0.52f, 0.58f, 0.62f), 120.f, SimY + 6.f, Small, 1.f, false);
        DrawText(Sim.HudLine, FLinearColor(0.86f, 0.9f, 0.94f), 36.f, SimY + 26.f, Small, 0.9f, false);
    }
    const FLinearColor InteractPanel = Prompt.bShowAuthorizeKeys
        ? FLinearColor(0.12f, 0.09f, 0.02f, 0.9f)
        : FLinearColor(0.07f, 0.06f, 0.025f, 0.84f);
    DrawPanel(20.f, InteractY, Width - 40.f, InteractHeight, InteractPanel);

    DrawText(Prompt.Banner, Prompt.bShowAuthorizeKeys
        ? FLinearColor(0.93f, 0.78f, 0.32f)
        : FLinearColor(0.7f, 0.82f, 0.74f), 36.f, InteractY + 10.f, Small, 1.f, false);
    DrawWrapped(Font, Prompt.Primary, 36.f, InteractY + 32.f, Width - 72.f, FLinearColor(0.96f, 0.94f, 0.84f), 0.9f, 2);
    DrawWrapped(Small, Prompt.Focus, 36.f, InteractY + 72.f, Width - 72.f, FLinearColor(0.72f, 0.78f, 0.7f), 0.9f, 1);

    if (Prompt.bShowAuthorizeKeys)
    {
        DrawKeyChip(36.f, InteractY + 96.f, TEXT("E"), TEXT("authorize"), FLinearColor(0.28f, 0.55f, 0.32f, 0.95f));
        DrawKeyChip(170.f, InteractY + 96.f, TEXT("X"), TEXT("deny"), FLinearColor(0.55f, 0.28f, 0.24f, 0.95f));
        DrawText(TEXT("F ask   C challenge"), FLinearColor(0.74f, 0.75f, 0.66f), 320.f, InteractY + 104.f, Small, 0.9f, false);
    }
    else
    {
        DrawWrapped(Small, Prompt.Hints, 36.f, InteractY + 94.f, Width - 72.f, FLinearColor(0.74f, 0.75f, 0.66f), 0.9f, 1);
        const FString MoveHint = (Mode && Mode->IsPilotingSurveyCraft())
            ? TEXT("WASD thrust   Mouse look   Shift boost   Space up   Ctrl down   L disembark")
            : TEXT("WASD walk   Mouse look   Shift jog   Space jump   L craft");
        DrawText(MoveHint, FLinearColor(0.58f, 0.6f, 0.54f), 36.f, InteractY + 112.f, Small, 0.85f, false);
    }

    if (Prompt.bHasFeedback)
    {
        const float ToastWidth = FMath::Clamp(Width - 80.f, 280.f, 720.f);
        const float ToastX = (Width - ToastWidth) * 0.5f;
        const float ToastY = InteractY - 56.f;
        const FLinearColor ToastColor = Prompt.bFeedbackPositive
            ? FLinearColor(0.08f, 0.22f, 0.14f, 0.92f)
            : FLinearColor(0.24f, 0.12f, 0.08f, 0.92f);
        DrawPanel(ToastX, ToastY, ToastWidth, 44.f, ToastColor);
        DrawText(Prompt.FeedbackKind, Prompt.bFeedbackPositive
            ? FLinearColor(0.7f, 0.92f, 0.74f)
            : FLinearColor(0.95f, 0.78f, 0.62f), ToastX + 14.f, ToastY + 6.f, Small, 1.f, false);
        DrawWrapped(Small, Prompt.FeedbackText, ToastX + 14.f, ToastY + 22.f, ToastWidth - 28.f, FLinearColor(0.92f, 0.94f, 0.9f), 0.9f, 1);
    }

    DrawRect(FLinearColor(0.92f, 0.9f, 0.78f, 0.85f), Width * 0.5f - 2.f, Height * 0.5f - 2.f, 4.f, 4.f);

    TArray<FOUMinimapTile> Tiles;
    if (Mode)
    {
        Mode->GetMinimapTiles(Tiles);
    }
    const float MapX = Width - 214.f;
    const float MapY = 18.f;
    DrawPanel(MapX, MapY, 196.f, 214.f, FLinearColor(0.02f, 0.025f, 0.02f, 0.8f));
    DrawText(TEXT("GRID"), FLinearColor(0.7f, 0.74f, 0.66f), MapX + 12.f, MapY + 8.f, Small, 1.f, false);
    int32 Dim = 1;
    for (const FOUMinimapTile& Tile : Tiles)
    {
        Dim = FMath::Max3(Dim, Tile.X + 1, Tile.Y + 1);
    }
    const float Cell = 150.f / static_cast<float>(Dim);
    const float GridX = MapX + 16.f;
    const float GridY = MapY + 32.f;
    for (const FOUMinimapTile& Tile : Tiles)
    {
        const float X = GridX + static_cast<float>(Tile.X) * Cell;
        const float Y = GridY + static_cast<float>(Dim - 1 - Tile.Y) * Cell;
        FLinearColor Fill(0.12f, 0.13f, 0.12f, 0.9f);
        if (Tile.bHarnessArtifact)
        {
            Fill = FLinearColor(0.62f, 0.38f, 0.14f, 0.95f);
        }
        else if (Tile.bAnomaly)
        {
            Fill = FLinearColor(0.72f, 0.55f, 0.16f, 0.95f);
        }
        else if (Tile.bMeasured)
        {
            Fill = FLinearColor(0.24f, 0.46f, 0.3f, 0.95f);
        }
        else if (Tile.bObserved)
        {
            Fill = FLinearColor(0.22f, 0.28f, 0.3f, 0.95f);
        }
        if (Tile.bCurrent)
        {
            DrawRect(FLinearColor(0.95f, 0.95f, 0.9f, 1.f), X - 2.f, Y - 2.f, Cell - 2.f, Cell - 2.f);
        }
        DrawRect(Fill, X, Y, Cell - 6.f, Cell - 6.f);
        if (Tile.bLoaded)
        {
            DrawRect(FLinearColor(0.35f, 0.62f, 0.86f, 1.f), X + 4.f, Y + 4.f, 6.f, 6.f);
        }
        if (Tile.bPreserved)
        {
            DrawRect(FLinearColor(0.95f, 0.95f, 0.95f, 1.f), X + Cell - 16.f, Y + 4.f, 6.f, 6.f);
        }
    }
    DrawText(TEXT("green measured  amber unresolved"), FLinearColor(0.68f, 0.7f, 0.62f), MapX + 10.f, MapY + 188.f, Small, 0.75f, false);
    DrawText(TEXT("orange harness  white border you"), FLinearColor(0.68f, 0.7f, 0.62f), MapX + 10.f, MapY + 200.f, Small, 0.75f, false);

    if (Mode && Mode->IsPartBuilderVisible())
    {
        const float BuilderX = Width - 430.f;
        const float BuilderY = 246.f;
        const float BuilderH = FMath::Min(360.f, Height - BuilderY - 160.f);
        DrawPanel(BuilderX, BuilderY, 412.f, BuilderH, FLinearColor(0.035f, 0.03f, 0.02f, 0.92f));
        DrawText(TEXT("PART BUILDER"), FLinearColor(0.9f, 0.78f, 0.42f), BuilderX + 16.f, BuilderY + 10.f, Small, 1.f, false);
        DrawText(TEXT("draft, not a cook"), FLinearColor(0.62f, 0.58f, 0.48f), BuilderX + 150.f, BuilderY + 10.f, Small, 1.f, false);
        DrawKeyChip(BuilderX + 16.f, BuilderY + 34.f, TEXT("N"), TEXT("begin"), FLinearColor(0.28f, 0.42f, 0.55f, 0.95f));
        DrawKeyChip(BuilderX + 120.f, BuilderY + 34.f, TEXT("M"), TEXT("mesh"), FLinearColor(0.28f, 0.42f, 0.55f, 0.95f));
        DrawKeyChip(BuilderX + 224.f, BuilderY + 34.f, TEXT("O"), TEXT("socket"), FLinearColor(0.28f, 0.42f, 0.55f, 0.95f));
        DrawKeyChip(BuilderX + 16.f, BuilderY + 70.f, TEXT("G"), TEXT("propose"), FLinearColor(0.42f, 0.48f, 0.22f, 0.95f));
        DrawKeyChip(BuilderX + 140.f, BuilderY + 70.f, TEXT("U"), TEXT("clear"), FLinearColor(0.48f, 0.28f, 0.22f, 0.95f));
        DrawKeyChip(BuilderX + 264.f, BuilderY + 70.f, TEXT("B"), TEXT("close"), FLinearColor(0.32f, 0.32f, 0.3f, 0.95f));
        DrawWrapped(
            Small,
            Mode->GetPartBuilderPanelText(),
            BuilderX + 16.f,
            BuilderY + 110.f,
            380.f,
            FLinearColor(0.9f, 0.9f, 0.84f),
            0.9f,
            14);
    }
    else if (Mode && Mode->IsBuilderAgentVisible())
    {
        const float AgentX = Width - 430.f;
        const float AgentY = 246.f;
        const float AgentH = FMath::Min(320.f, Height - AgentY - 160.f);
        DrawPanel(AgentX, AgentY, 412.f, AgentH, FLinearColor(0.04f, 0.035f, 0.02f, 0.92f));
        DrawText(TEXT("AI BUILDER"), FLinearColor(0.88f, 0.72f, 0.38f), AgentX + 16.f, AgentY + 10.f, Small, 1.f, false);
        DrawText(TEXT("FSM, not an LLM"), FLinearColor(0.62f, 0.58f, 0.48f), AgentX + 140.f, AgentY + 10.f, Small, 1.f, false);
        DrawKeyChip(AgentX + 16.f, AgentY + 34.f, TEXT("H"), TEXT("dispatch"), FLinearColor(0.42f, 0.48f, 0.22f, 0.95f));
        DrawKeyChip(AgentX + 150.f, AgentY + 34.f, TEXT("E"), TEXT("authorize"), FLinearColor(0.28f, 0.48f, 0.32f, 0.95f));
        DrawKeyChip(AgentX + 290.f, AgentY + 34.f, TEXT("K"), TEXT("close"), FLinearColor(0.32f, 0.32f, 0.3f, 0.95f));
        DrawWrapped(
            Small,
            Mode->GetBuilderAgentStatusText(),
            AgentX + 16.f,
            AgentY + 78.f,
            380.f,
            FLinearColor(0.9f, 0.9f, 0.84f),
            0.9f,
            14);
    }
    else if (Mode && Mode->IsJournalVisible())
    {
        const float JournalX = Width - 430.f;
        const float JournalY = 246.f;
        DrawPanel(JournalX, JournalY, 412.f, FMath::Min(340.f, Height - JournalY - 160.f), FLinearColor(0.02f, 0.03f, 0.035f, 0.9f));
        DrawText(TEXT("FIELD JOURNAL"), FLinearColor(0.62f, 0.78f, 0.84f), JournalX + 16.f, JournalY + 10.f, Small, 1.f, false);
        DrawText(TEXT("record, not a score"), FLinearColor(0.55f, 0.62f, 0.58f), JournalX + 150.f, JournalY + 10.f, Small, 1.f, false);
        DrawWrapped(
            Small,
            Mode->GetFieldJournalText(),
            JournalX + 16.f,
            JournalY + 34.f,
            380.f,
            FLinearColor(0.86f, 0.9f, 0.88f),
            0.9f,
            16);
    }

    if (Mode && Mode->IsAuditVisible() && !Mode->IsPartBuilderVisible() && !Mode->IsBuilderAgentVisible())
    {
        DrawPanel(Width - 390.f, 246.f, 372.f, 220.f, FLinearColor(0.02f, 0.02f, 0.03f, 0.86f));
        DrawText(TEXT("AUDIT TAIL"), FLinearColor(0.78f, 0.74f, 0.55f), Width - 374.f, 256.f, Small, 1.f, false);
        TArray<FString> AuditLines;
        Mode->GetAuditTail(AuditLines);
        float AuditY = 280.f;
        if (AuditLines.Num() == 0)
        {
            DrawText(TEXT("No audit records yet."), FLinearColor(0.75f, 0.75f, 0.7f), Width - 374.f, AuditY, Small, 0.9f, false);
        }
        for (const FString& Line : AuditLines)
        {
            DrawWrapped(Small, Line, Width - 374.f, AuditY, 348.f, FLinearColor(0.82f, 0.84f, 0.78f), 0.85f, 2);
            AuditY += 34.f;
        }
    }
}

void AOUSurveyHUD::DrawPanel(float X, float Y, float Width, float Height, const FLinearColor& Color)
{
    DrawRect(Color, X, Y, Width, Height);
}

void AOUSurveyHUD::DrawKeyChip(float X, float Y, const FString& Key, const FString& Label, const FLinearColor& Color)
{
    DrawRect(Color, X, Y, 28.f, 28.f);
    DrawText(Key, FLinearColor(0.98f, 0.98f, 0.94f), X + 8.f, Y + 5.f, GEngine ? GEngine->GetMediumFont() : nullptr, 1.f, false);
    DrawText(Label, FLinearColor(0.9f, 0.9f, 0.82f), X + 36.f, Y + 6.f, GEngine ? GEngine->GetSmallFont() : nullptr, 1.f, false);
}

float AOUSurveyHUD::DrawWrapped(UFont* Font, const FString& Text, float X, float Y, float MaxWidth, const FLinearColor& Color, float Scale, int32 MaxLines)
{
    if (!Font || !Canvas || MaxLines <= 0)
    {
        return Y;
    }
    TArray<FString> Words;
    Text.ParseIntoArrayWS(Words);
    if (Words.Num() == 0)
    {
        DrawText(Text, Color, X, Y, Font, Scale, false);
        return Y + 18.f * Scale;
    }

    FString Line;
    int32 LinesDrawn = 0;
    auto Flush = [&]()
    {
        if (Line.IsEmpty() || LinesDrawn >= MaxLines)
        {
            return;
        }
        DrawText(Line, Color, X, Y, Font, Scale, false);
        Y += 18.f * Scale;
        ++LinesDrawn;
        Line.Reset();
    };

    for (int32 Index = 0; Index < Words.Num() && LinesDrawn < MaxLines; ++Index)
    {
        const FString Next = Line.IsEmpty() ? Words[Index] : Line + TEXT(" ") + Words[Index];
        float XL = 0.f;
        float YL = 0.f;
        Canvas->TextSize(Font, Next, XL, YL);
        if (XL > MaxWidth && !Line.IsEmpty())
        {
            Flush();
            Line = Words[Index];
        }
        else
        {
            Line = Next;
        }
    }
    if (LinesDrawn < MaxLines)
    {
        Flush();
    }
    return Y;
}

FLinearColor AOUSurveyHUD::ColorForKind(const FString& Kind) const
{
    if (Kind == TEXT("Observation"))
    {
        return FLinearColor(0.42f, 0.72f, 0.84f);
    }
    if (Kind == TEXT("Interpretation"))
    {
        return FLinearColor(0.9f, 0.72f, 0.34f);
    }
    if (Kind == TEXT("Uncertainty"))
    {
        return FLinearColor(0.72f, 0.58f, 0.86f);
    }
    if (Kind == TEXT("Proposal"))
    {
        return FLinearColor(0.93f, 0.78f, 0.32f);
    }
    if (Kind == TEXT("Limit"))
    {
        return FLinearColor(0.86f, 0.42f, 0.34f);
    }
    if (Kind == TEXT("Acknowledgement"))
    {
        return FLinearColor(0.52f, 0.78f, 0.56f);
    }
    return FLinearColor(0.72f, 0.74f, 0.7f);
}

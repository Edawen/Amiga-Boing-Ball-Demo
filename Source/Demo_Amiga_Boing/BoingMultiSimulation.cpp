// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
// Copyright 2026 Edward Teach Computing. All rights reserved.
// Continuous ballistic collision detection and bounded unilateral contact resolution.
#include "BoingMultiSimulation.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace Boing::MultiSimulationDetail
{
constexpr double NoHit = std::numeric_limits<double>::infinity();
constexpr double InvalidTime = std::numeric_limits<double>::quiet_NaN();
constexpr double ContactTolerance = 1e-7; // cm
constexpr double PositionTolerance = 1e-9; // cm
constexpr double VelocityTolerance = 1e-8; // cm/s
constexpr double SupportTolerance = 1e-7; // cm/s^2
constexpr double QuietSpeed = 1e-4; // cm/s
constexpr double InelasticRestSpeed = 0.1; // cm/s
constexpr std::uint64_t BatchLimit = 256;
constexpr std::uint64_t ProjectionLimit = 4096;
constexpr int RestitutionAttempts = 9;
constexpr std::size_t NoBall = MultiSimulation::MaxBalls;

Vector operator+(Vector A, Vector B) { return {A.X + B.X, A.Y + B.Y, A.Z + B.Z}; }
Vector operator-(Vector A, Vector B) { return {A.X - B.X, A.Y - B.Y, A.Z - B.Z}; }
Vector operator*(Vector A, double Scale) { return {A.X * Scale, A.Y * Scale, A.Z * Scale}; }
double Dot(Vector A, Vector B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
double Length(Vector A) { return std::hypot(A.X, A.Y, A.Z); }
bool Finite(Vector A) { return std::isfinite(A.X) && std::isfinite(A.Y) && std::isfinite(A.Z); }

/** Radius-inset boundaries for a room centered in X/Y. */
CenterBounds Bounds(Vector Room, double Radius)
{
    return {{Radius - Room.X * 0.5, Radius - Room.Y * 0.5, Radius},
        {Room.X * 0.5 - Radius, Room.Y * 0.5 - Radius, Room.Z - Radius}};
}

/** Signed distance to a radius-inset face, positive on the allowed side. */
double WallGap(Vector Position, const CenterBounds& Range, int Face)
{
    const int Axis = Face / 2;
    return Face % 2 == 0 ? Position[Axis] - Range.Min[Axis] : Range.Max[Axis] - Position[Axis];
}

/** A normal constraint between two spheres or between a sphere and the room. */
struct Constraint
{
    std::size_t A, B;
    int Face;
    Vector Normal;
    double Gap;
    double Incoming = 0;
    double Target = 0;
    double Multiplier = 0;
};

using Field = std::array<Vector, MultiSimulation::MaxBalls>;
using Weights = std::array<double, MultiSimulation::MaxBalls>;
using Ranges = std::array<CenterBounds, MultiSimulation::MaxBalls>;

double RelativeNormal(const Field& Values, const Constraint& C)
{
    return Dot(C.B == NoBall ? Values[C.A] : Values[C.A] - Values[C.B], C.Normal);
}

/** Project coupled inequalities with accumulated nonnegative multipliers and a residual test. */
bool Project(std::vector<Constraint>& Contacts, Field& Values, const Weights& InverseMass,
    double Tolerance, std::uint64_t& Iterations)
{
    // Long coupled chains propagate load slowly with unit relaxation. Keep independent
    // wall and sparse groups on the unit update so those simple constraints settle in one pass.
    const bool Dense = Contacts.size() >= 16 && std::count_if(Contacts.begin(), Contacts.end(),
        [](const auto& C) { return C.B != NoBall; }) >= 8;
    const double Relaxation = Dense ? 1.9 : 1;
    for (std::uint64_t Pass = 0; Pass < ProjectionLimit; ++Pass)
    {
        bool Satisfied = true;
        for (const auto& C : Contacts)
        {
            const double Residual = RelativeNormal(Values, C) - C.Target;
            if (!std::isfinite(Residual)) return false;
            if (Residual < -Tolerance || (C.Multiplier > 0 && Residual > Tolerance))
            {
                Satisfied = false;
                break;
            }
        }
        if (Satisfied) return true;
        for (auto& C : Contacts)
        {
            const double WeightB = C.B == NoBall ? 0 : InverseMass[C.B];
            const double Weight = InverseMass[C.A] + WeightB;
            const double Next = std::max(0.0, C.Multiplier + Relaxation * (C.Target - RelativeNormal(Values, C)) / Weight);
            const double Change = Next - C.Multiplier;
            if (!std::isfinite(Change)) return false;
            Values[C.A] = Values[C.A] + C.Normal * (Change * InverseMass[C.A]);
            if (C.B != NoBall) Values[C.B] = Values[C.B] - C.Normal * (Change * WeightB);
            C.Multiplier = Next;
        }
        ++Iterations;
    }
    return false;
}

/** Collect a deterministic batch, including touching neighbors that can transmit load. */
bool Collect(const MultiState& State, const MultiParameters& P, const Ranges& Room,
    std::vector<Constraint>& Contacts)
{
    Contacts.clear();
    for (std::size_t A = 0; A < State.Balls.size(); ++A)
    {
        const auto Position = State.Balls[A].Position;
        if (!Finite(Position) || !Finite(State.Balls[A].Velocity)) return false;
        for (int Face = 0; Face < 6; ++Face)
        {
            const double Gap = WallGap(Position, Room[A], Face);
            if (Gap < -ContactTolerance) return false;
            if (Gap <= ContactTolerance)
            {
                Vector Normal;
                Normal[Face / 2] = Face % 2 == 0 ? 1.0 : -1.0;
                Contacts.push_back({A, NoBall, Face, Normal, Gap});
            }
        }
        for (std::size_t B = A + 1; B < State.Balls.size(); ++B)
        {
            const Vector Delta = Position - State.Balls[B].Position;
            const double Radius = P.Balls[A].Radius + P.Balls[B].Radius;
            const double Candidate = Radius + ContactTolerance;
            if (std::abs(Delta.X) > Candidate || std::abs(Delta.Y) > Candidate || std::abs(Delta.Z) > Candidate)
                continue;
            const double Distance = Length(Delta);
            const double Gap = Distance - Radius;
            if (!std::isfinite(Gap) || Gap < -ContactTolerance || Distance == 0) return false;
            if (Gap <= ContactTolerance) Contacts.push_back({A, B, 0, Delta * (1 / Distance), Gap});
        }
    }
    return true;
}

/** Remove bounded roundoff overlap without integrating through an invalid intersection. */
bool CorrectRoundoff(std::vector<Constraint>& Contacts, MultiState& State, const Weights& InverseMass)
{
    bool NeedsCorrection = false;
    for (auto& C : Contacts)
    {
        C.Target = -C.Gap;
        NeedsCorrection = NeedsCorrection || C.Gap < -PositionTolerance;
    }
    if (!NeedsCorrection) return true;
    Field Correction{};
    std::uint64_t Iterations = 0;
    if (!Project(Contacts, Correction, InverseMass, PositionTolerance, Iterations)) return false;
    for (std::size_t A = 0; A < State.Balls.size(); ++A)
    {
        if (Length(Correction[A]) > ContactTolerance) return false;
        State.Balls[A].Position = State.Balls[A].Position + Correction[A];
    }
    return true;
}

/** Resolve normal impact impulses against pre-batch restitution targets and publish impacts. */
bool ResolveImpacts(std::vector<Constraint>& Contacts, const MultiParameters& P, MultiState& State,
    Field& Velocity, const Weights& InverseMass, double Seconds, std::uint64_t& Sequence,
    MultiStepMetrics& Metrics, std::vector<MultiContact>* Events)
{
    bool Closing = false;
    for (auto& C : Contacts)
    {
        C.Incoming = -RelativeNormal(Velocity, C);
        Closing = Closing || C.Incoming > VelocityTolerance;
    }
    if (!Closing) return true;
    if (++Metrics.ContactBatches > BatchLimit) return false;
    const Field Before = Velocity;
    bool Solved = false;
    // Mixed arriving and separating constraints can otherwise inject energy when a previously
    // separating contact becomes active. Retry with reduced restitution, ending at compression only.
    for (int Attempt = 0; Attempt < RestitutionAttempts; ++Attempt)
    {
        const double Scale = Attempt + 1 == RestitutionAttempts ? 0 : std::ldexp(1.0, -Attempt);
        Velocity = Before;
        for (auto& C : Contacts)
        {
            const double Restitution = C.B == NoBall ? P.Balls[C.A].Restitution
                : std::min(P.Balls[C.A].Restitution, P.Balls[C.B].Restitution);
            const double Bounce = Scale * C.Incoming * Restitution;
            const double RestSpeed = Restitution < 1 ? InelasticRestSpeed : QuietSpeed;
            C.Target = Bounce > RestSpeed ? Bounce : 0;
            C.Multiplier = 0;
        }
        if (!Project(Contacts, Velocity, InverseMass, VelocityTolerance, Metrics.ImpulseIterations)) continue;
        double EnergyChange = 0;
        double WorkTolerance = 0;
        for (const auto& C : Contacts)
        {
            const double Outgoing = RelativeNormal(Velocity, C);
            EnergyChange += 0.5 * C.Multiplier * (Outgoing - C.Incoming);
            WorkTolerance += C.Multiplier * (VelocityTolerance + 16 * std::numeric_limits<double>::epsilon()
                * (std::abs(Outgoing) + std::abs(C.Incoming)));
        }
        if (std::isfinite(EnergyChange) && std::isfinite(WorkTolerance) && EnergyChange <= WorkTolerance)
        {
            Solved = true;
            break;
        }
    }
    if (!Solved) return false;

    for (const auto& C : Contacts)
    {
        if (C.Multiplier <= 0 || C.Incoming <= QuietSpeed) continue;
        auto& A = State.Balls[C.A];
        const bool Pair = C.B != NoBall;
        std::uint64_t BallB = 0;
        if (Pair)
        {
            auto& B = State.Balls[C.B];
            BallB = B.Id;
            ++A.PairImpacts;
            ++B.PairImpacts;
            ++Metrics.PairImpacts;
        }
        else
        {
            ++A.BoundaryImpacts[C.Face];
            ++Metrics.BoundaryImpacts;
        }
        ++Sequence;
        if (Events)
        {
            Events->push_back({Seconds, A.Id, BallB, static_cast<Boundary>(C.Face),
                A.Position - C.Normal * P.Balls[C.A].Radius, C.Normal, C.Incoming,
                std::max(0.0, RelativeNormal(Velocity, C)), C.Multiplier, Sequence, A.Position});
        }
    }
    return true;
}

/** Balance sustained inward acceleration at quiet contacts, accounting for sphere curvature. */
bool SupportContacts(std::vector<Constraint>& Contacts, const MultiParameters& P, const Field& Velocity,
    Field& Acceleration, const Weights& InverseMass, MultiStepMetrics& Metrics)
{
    Contacts.erase(std::remove_if(Contacts.begin(), Contacts.end(), [&Velocity](const auto& C)
        { return RelativeNormal(Velocity, C) > VelocityTolerance; }), Contacts.end());
    for (auto& C : Contacts)
    {
        C.Target = 0;
        if (C.B == NoBall) continue;
        const Vector Relative = Velocity[C.A] - Velocity[C.B];
        const Vector Tangent = Relative - C.Normal * Dot(Relative, C.Normal);
        C.Target = -Dot(Tangent, Tangent) / (P.Balls[C.A].Radius + P.Balls[C.B].Radius);
    }
    constexpr int RadialRetryLimit = 8;
    for (int Attempt = 0; Attempt <= RadialRetryLimit; ++Attempt)
    {
        Acceleration.fill({0, 0, -P.Gravity});
        for (auto& C : Contacts)
        {
            C.Multiplier = 0;
            if (Attempt == RadialRetryLimit) C.Target = 0;
        }
        if (!Project(Contacts, Acceleration, InverseMass, SupportTolerance, Metrics.SupportIterations)) return false;

        bool Retry = false;
        for (auto& C : Contacts)
        {
            if (C.B == NoBall || C.Multiplier <= 0 || C.Target >= 0) continue;
            const Vector RelativeVelocity = Velocity[C.A] - Velocity[C.B];
            const Vector RelativeAcceleration = Acceleration[C.A] - Acceleration[C.B];
            // Active curvature support cancels the quadratic gap term. If the cubic term
            // points inward as the normal turns, use a radial constraint for this segment.
            if (Dot(RelativeVelocity, RelativeAcceleration) < 0)
            {
                C.Target = 0;
                Retry = true;
            }
        }
        if (!Retry) return true;
    }
    return false;
}

/** First crossing of a wall by a uniformly accelerated coordinate. */
double WallTime(double Gap, double Speed, double Acceleration)
{
    if (Gap <= ContactTolerance && std::abs(Speed) <= VelocityTolerance
        && std::abs(Acceleration) <= SupportTolerance) return NoHit;
    Gap = std::max(0.0, Gap);
    if (Gap == 0 && Speed > VelocityTolerance) return 0;
    if (Acceleration == 0) return Speed > 0 ? Gap / Speed : NoHit;
    const double Discriminant = std::fma(2 * Acceleration, Gap, Speed * Speed);
    if (!std::isfinite(Discriminant)) return InvalidTime;
    if (Discriminant <= 0) return NoHit;
    const double CrossingSpeed = std::sqrt(Discriminant);
    const double Time = Speed > 0 ? 2 * Gap / (Speed + CrossingSpeed) : (CrossingSpeed - Speed) / Acceleration;
    return Time >= 0 ? Time : NoHit;
}

using Polynomial = std::array<double, 5>;

double Evaluate(const Polynomial& P, int Degree, double Time)
{
    double Result = P[Degree];
    for (int Power = Degree - 1; Power >= 0; --Power) Result = std::fma(Result, Time, P[Power]);
    return Result;
}

/** Isolate real roots by splitting at derivative roots, then bisect monotone intervals. */
int Roots(const Polynomial& P, int Degree, std::array<double, 4>& Result, bool CrossingOnly)
{
    while (Degree > 0 && P[Degree] == 0) --Degree;
    if (Degree == 0) return 0;
    Polynomial Derivative{};
    for (int Power = 1; Power <= Degree; ++Power) Derivative[Power - 1] = Power * P[Power];
    std::array<double, 4> Critical{};
    const int CriticalCount = Roots(Derivative, Degree - 1, Critical, false);
    int Count = 0;
    double Left = 0;
    double LeftValue = P[0];
    for (int Interval = 0; Interval <= CriticalCount; ++Interval)
    {
        const double Right = Interval < CriticalCount ? Critical[Interval] : 1.0;
        const double RightValue = Evaluate(P, Degree, Right);
        const bool Falling = LeftValue > 0 && RightValue <= 0;
        if (Falling || (!CrossingOnly && LeftValue < 0 && RightValue >= 0))
        {
            double Lower = Left;
            double Upper = Right;
            for (int Pass = 0; Pass < 64; ++Pass)
            {
                const double Middle = (Lower + Upper) * 0.5;
                if (Middle == Lower || Middle == Upper) break;
                const double Value = Evaluate(P, Degree, Middle);
                if ((Falling && Value > 0) || (!Falling && Value < 0)) Lower = Middle;
                else Upper = Middle;
            }
            Result[Count++] = Upper;
            if (CrossingOnly) return Count;
        }
        Left = Right;
        LeftValue = RightValue;
    }
    return Count;
}

/** First approaching sphere contact over a ballistic segment. Shared gravity cancels exactly. */
double PairTime(Vector Position, Vector Delta, Vector Curve, double Radius, double Remaining)
{
    const double Reach = Radius + ContactTolerance;
    for (int Axis = 0; Axis < 3; ++Axis)
    {
        if (std::abs(Position[Axis]) > Reach + std::abs(Delta[Axis]) + std::abs(Curve[Axis])) return NoHit;
    }
    const double Distance = Length(Position);
    const bool Touching = Distance - Radius <= ContactTolerance;
    const double Linear = Dot(Position, Delta);
    if (!std::isfinite(Distance) || !std::isfinite(Linear)) return InvalidTime;
    const double CurrentSpeed = Linear / (Distance * Remaining);
    if (Touching && CurrentSpeed < -VelocityTolerance) return 0;
    const double Offset = (Distance - Radius) * (Distance + Radius);
    const double MotionSquared = Dot(Delta, Delta);
    if (!std::isfinite(Offset) || !std::isfinite(MotionSquared)) return InvalidTime;
    if (Curve.X == 0 && Curve.Y == 0 && Curve.Z == 0)
    {
        if (Touching || Linear >= 0) return NoHit;
        // Derive the discriminant from perpendicular separation to avoid cancellation on long, fast sweeps.
        const Vector Cross{Position.Y * Delta.Z - Position.Z * Delta.Y,
            Position.Z * Delta.X - Position.X * Delta.Z, Position.X * Delta.Y - Position.Y * Delta.X};
        const double Discriminant = std::fma(MotionSquared, Radius * Radius, -Dot(Cross, Cross));
        if (!std::isfinite(Discriminant)) return InvalidTime;
        return Discriminant <= 0 ? NoHit : Remaining * (Offset / (-Linear + std::sqrt(Discriminant)));
    }

    Polynomial P{std::max(0.0, Offset), 2 * Linear, MotionSquared + 2 * Dot(Position, Curve),
        2 * Dot(Delta, Curve), Dot(Curve, Curve)};
    if (std::any_of(P.begin(), P.end(), [](double Coefficient) { return !std::isfinite(Coefficient); })) return InvalidTime;
    if (Touching)
    {
        P[0] = 0;
        if (std::abs(CurrentSpeed) <= VelocityTolerance)
        {
            P[1] = 0;
            const double GapAcceleration = P[2] / (Distance * Remaining * Remaining);
            if (std::abs(GapAcceleration) <= SupportTolerance) P[2] = 0;
        }
        // Remove the origin root to test a later return and detect immediate entry.
        int Leading = 1;
        while (Leading < 4 && P[Leading] == 0) ++Leading;
        if (P[Leading] < 0)
        {
            // A projected quiet contact can begin within roundoff on the inward side.
            // Test a permitted positional error before treating the origin as reentry.
            P[0] = std::max(0.0, Offset) + PositionTolerance * (Distance + Radius);
        }
        else
        {
            for (int Power = 0; Power < 5; ++Power) P[Power] = Power + Leading < 5 ? P[Power + Leading] : 0;
        }
    }
    std::array<double, 4> Crossing{};
    return Roots(P, 4, Crossing, true) == 0 ? NoHit : Remaining * Crossing[0];
}

/** Search every face and unordered pair for the first upcoming contact. */
double NextImpact(const MultiState& State, const MultiParameters& P, const Ranges& Room,
    const Field& Velocity, const Field& Acceleration, double Remaining, MultiStepMetrics& Metrics)
{
    double Earliest = NoHit;
    for (std::size_t A = 0; A < State.Balls.size(); ++A)
    {
        const auto Position = State.Balls[A].Position;
        for (int Face = 0; Face < 6; ++Face)
        {
            const int Axis = Face / 2;
            const double Sign = Face % 2 == 0 ? -1 : 1;
            const double Time = WallTime(WallGap(Position, Room[A], Face), Sign * Velocity[A][Axis],
                Sign * Acceleration[A][Axis]);
            if (std::isnan(Time)) return InvalidTime;
            Earliest = std::min(Earliest, Time);
            ++Metrics.BoundaryTests;
        }
        for (std::size_t B = A + 1; B < State.Balls.size(); ++B)
        {
            const double Time = PairTime(Position - State.Balls[B].Position, (Velocity[A] - Velocity[B]) * Remaining,
                (Acceleration[A] - Acceleration[B]) * (0.5 * Remaining * Remaining),
                P.Balls[A].Radius + P.Balls[B].Radius, Remaining);
            if (std::isnan(Time)) return InvalidTime;
            Earliest = std::min(Earliest, Time);
            ++Metrics.PairTests;
        }
    }
    return Earliest;
}

/** Integrate each center with exact constant acceleration over the collision-free interval. */
void Drift(MultiState& State, const Field& Velocity, const Field& Acceleration, double Duration)
{
    for (std::size_t A = 0; A < State.Balls.size(); ++A)
    {
        auto& Ball = State.Balls[A];
        for (int Axis = 0; Axis < 3; ++Axis)
        {
            Ball.Position[Axis] = std::fma(Duration, std::fma(0.5 * Duration, Acceleration[A][Axis],
                Velocity[A][Axis]), Ball.Position[Axis]);
            Ball.Velocity[Axis] = std::fma(Duration, Acceleration[A][Axis], Velocity[A][Axis]);
        }
    }
}

/** Evaluate independent torque-free rotation from total fixed-step time. */
Quaternion Rotation(Vector Spin, double Seconds)
{
    const double Magnitude = Length(Spin);
    if (Magnitude == 0) return {};
    const double HalfAngle = std::remainder(Magnitude * (0.5 * Seconds), 6.28318530717958647692);
    const Vector Imaginary = Spin * (std::sin(HalfAngle) / Magnitude);
    return {Imaginary.X, Imaginary.Y, Imaginary.Z, std::cos(HalfAngle)};
}
}

namespace Boing
{
bool MultiSimulation::Reset(const MultiParameters& NewParameters)
{
    using namespace MultiSimulationDetail;
    MultiParameters New = NewParameters;
    if (New.Balls.empty() || New.Balls.size() > MaxBalls || !Finite(New.RoomSize)
        || !std::isfinite(New.Gravity) || New.Gravity < 0) return false;
    std::sort(New.Balls.begin(), New.Balls.end(), [](const auto& A, const auto& B) { return A.Id < B.Id; });
    MultiState Start;
    Start.Balls.reserve(New.Balls.size());
    Ranges Room{};
    std::uint64_t Previous = 0;
    for (const auto& Ball : New.Balls)
    {
        if (Ball.Id <= Previous || !std::isfinite(Ball.Radius) || Ball.Radius <= ContactTolerance
            || !std::isfinite(Ball.Mass) || Ball.Mass <= 0 || !std::isfinite(2 / Ball.Mass)
            || !std::isfinite(Ball.Restitution) || Ball.Restitution < 0 || Ball.Restitution > 1
            || !Finite(Ball.StartPosition) || !std::isfinite(Length(Ball.StartVelocity))
            || !std::isfinite(Length(Ball.AngularVelocity))) return false;
        const auto Range = Bounds(New.RoomSize, Ball.Radius);
        for (int Axis = 0; Axis < 3; ++Axis)
        {
            if (Range.Max[Axis] - Range.Min[Axis] <= 2 * ContactTolerance
                || Ball.StartPosition[Axis] < Range.Min[Axis] || Ball.StartPosition[Axis] > Range.Max[Axis]) return false;
        }
        Room[Start.Balls.size()] = Range;
        Start.Balls.push_back({Ball.Id, Ball.StartPosition, Ball.StartVelocity, Ball.AngularVelocity, {}});
        Previous = Ball.Id;
    }
    std::vector<Constraint> Contacts;
    if (!Collect(Start, New, Room, Contacts)) return false;
    for (const auto& C : Contacts)
    {
        if (C.Gap < -PositionTolerance) return false;
    }
    Settings = std::move(New);
    Current = std::move(Start);
    LastMetrics = {};
    StepIndex = 0;
    Sequence = 0;
    return true;
}

bool MultiSimulation::AdvanceStep(std::vector<MultiContact>* Events)
{
    using namespace MultiSimulationDetail;
    if (Current.Balls.empty()) return false;
    MultiState Next = Current;
    MultiStepMetrics Metrics;
    std::uint64_t NextSequence = Sequence;
    std::vector<MultiContact> Observations;
    std::vector<Constraint> Contacts;
    Ranges Room{};
    Weights InverseMass{};
    for (std::size_t A = 0; A < Next.Balls.size(); ++A)
    {
        Room[A] = Bounds(Settings.RoomSize, Settings.Balls[A].Radius);
        InverseMass[A] = 1 / Settings.Balls[A].Mass;
    }
    Field Velocity{};
    Field Acceleration{};
    double Remaining = StepSeconds;
    for (std::uint64_t Segment = 0; Segment <= BatchLimit + 1; ++Segment)
    {
        if (!Collect(Next, Settings, Room, Contacts) || !CorrectRoundoff(Contacts, Next, InverseMass)) return false;
        for (std::size_t A = 0; A < Next.Balls.size(); ++A) Velocity[A] = Next.Balls[A].Velocity;
        if (!ResolveImpacts(Contacts, Settings, Next, Velocity, InverseMass, Current.Seconds + (StepSeconds - Remaining),
            NextSequence, Metrics, Events ? &Observations : nullptr)) return false;
        if (Remaining == 0)
        {
            Next.Seconds = static_cast<double>(StepIndex + 1) * StepSeconds;
            for (std::size_t A = 0; A < Next.Balls.size(); ++A)
            {
                Next.Balls[A].Velocity = Velocity[A];
                Next.Balls[A].Rotation = Rotation(Next.Balls[A].AngularVelocity, Next.Seconds);
                if (!std::isfinite(Next.Balls[A].Rotation.W) || !Finite(Velocity[A])) return false;
            }
            ++StepIndex;
            Current = std::move(Next);
            LastMetrics = Metrics;
            Sequence = NextSequence;
            if (Events) *Events = std::move(Observations);
            return true;
        }
        if (!SupportContacts(Contacts, Settings, Velocity, Acceleration, InverseMass, Metrics)) return false;
        const double Impact = NextImpact(Next, Settings, Room, Velocity, Acceleration, Remaining, Metrics);
        if (std::isnan(Impact) || Impact <= 0) return false;
        const double Duration = std::min(Impact, Remaining);
        Drift(Next, Velocity, Acceleration, Duration);
        Remaining -= Duration;
    }
    return false;
}
}

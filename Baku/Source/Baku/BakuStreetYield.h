#pragma once
namespace BakuStreet
{
    // Distances in metres, speed in m/s. Positive lateral speed points right.
    inline float YieldLimit(double along, double side, double height, double lateralSpeed,
                            double speed, double halfLength, double halfWidth)
    {
        if (height > 2.2 || height < -2.2 || along < 0 || along > 55) return 999.f;
        const double gap = along - halfLength - 1.4;
        const double t = gap <= 0 ? 0 : gap / (speed > 2 ? speed : 2);
        const double projected = side + lateralSpeed * (t < 1.6 ? t : 1.6);
        const double margin = halfWidth + 0.55;
        if ((side > margin && projected > margin) || (side < -margin && projected < -margin)) return 999.f;
        return gap <= 0 ? 0.f : float(gap * 0.78);
    }
}

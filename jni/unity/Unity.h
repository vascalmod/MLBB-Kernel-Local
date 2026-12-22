#ifndef NAZG_UNITY_H
#define NAZG_UNITY_H

#include "mem/Backend.h"

namespace Unity {

    struct Matrix {
        float _11, _12, _13, _14;
        float _21, _22, _23, _24;
        float _31, _32, _33, _34;
        float _41, _42, _43, _44;
    };

    bool WorldToScreen(const Matrix& viewMatrix, const Vector2& screen,const Vector3& pos, Vector2& out) {

        if(pos == Vector3::Zero()) return false;

        Vector4 clipCoords;
        clipCoords.X = pos.X * viewMatrix._11 + pos.Y * viewMatrix._21 + pos.Z * viewMatrix._31 + viewMatrix._41;
        clipCoords.Y = pos.X * viewMatrix._12 + pos.Y * viewMatrix._22 + pos.Z * viewMatrix._32 + viewMatrix._42;
        clipCoords.Z = pos.X * viewMatrix._13 + pos.Y * viewMatrix._23 + pos.Z * viewMatrix._33 + viewMatrix._43;
        clipCoords.W = pos.X * viewMatrix._14 + pos.Y * viewMatrix._24 + pos.Z * viewMatrix._34 + viewMatrix._44;

        if (clipCoords.W < 0.001f) return false;

        Vector3 ndc;
        ndc.X = clipCoords.X / clipCoords.W;
        ndc.Y = clipCoords.Y / clipCoords.W;

        // Convert NDC to screen coordinates
        Vector3 screenPos;
        screenPos.X = (ndc.X + 1.0f) * (screen.X / 2);
        screenPos.Y = (1.0f - ndc.Y) * (screen.Y / 2);
        screenPos.Z = clipCoords.W;

        out.X = screenPos.X;
        out.Y = screenPos.Y;

        return true;
    }

}

#endif
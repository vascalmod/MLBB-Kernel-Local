#pragma once

namespace SecurityGuard {

void Initialize();
void MarkLoginSuccess();
void ClearSession();

bool IsTampered();
bool IsAuthenticated();

bool Tick();

void Shutdown();

} // namespace SecurityGuard

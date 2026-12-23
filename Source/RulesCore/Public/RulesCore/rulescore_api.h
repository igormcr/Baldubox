#pragma once

// UBT define RULESCORE_API para o módulo e para quem depende dele.
// No build standalone (CMake) o fallback vazio mantém os headers puros.
#ifndef RULESCORE_API
	#define RULESCORE_API
#endif

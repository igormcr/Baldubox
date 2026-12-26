cmake_minimum_required(VERSION 3.20)
project(RulesCoreTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Fonte única: os .cpp puros vivem em Source/RulesCore/ e são compilados
# também pelo UBT. RulesCoreModule.cpp fica de fora (é o único com UE).
set(RULESCORE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
set(RULESCORE_PUBLIC "${RULESCORE_ROOT}/Source/RulesCore/Public")

add_library(rulescore STATIC
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Dice.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Attributes.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/ActionEconomy.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Conditions.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Damage.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Encounter.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Grid.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Log.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Movement.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Surfaces.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Combatant.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/TurnManager.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/Abilities.cpp"
	"${RULESCORE_ROOT}/Source/RulesCore/Private/RulesCore/ActionsBg3.cpp"
)
target_include_directories(rulescore PUBLIC "${RULESCORE_PUBLIC}")
target_compile_features(rulescore PUBLIC cxx_std_20)

# Regra do projeto: C++ puro, sem exceções e sem RTTI (só no RulesCore).
if(MSVC)
	target_compile_options(rulescore PRIVATE /EHs-c- /GR-)
else()
	target_compile_options(rulescore PRIVATE -fno-exceptions -fno-rtti)
endif()

# Catch2 v3 baixado na primeira configuração.
include(FetchContent)
FetchContent_Declare(Catch2
	GIT_REPOSITORY https://github.com/catchorg/Catch2.git
	GIT_TAG v3.9.1
	GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Catch2)

add_executable(rulescore_tests
	test_dice.cpp
	test_attributes.cpp
	test_movement.cpp
	test_action_economy.cpp
	test_conditions.cpp
	test_damage.cpp
	test_encounter.cpp
	test_log.cpp
	test_grid.cpp
	test_arena.cpp
	test_city.cpp
	test_surfaces.cpp
	test_combatant.cpp
	test_turn_manager.cpp
	test_abilities.cpp
	test_actions_bg3.cpp
)
target_link_libraries(rulescore_tests PRIVATE rulescore Catch2::Catch2WithMain)

enable_testing()
list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
include(Catch)
catch_discover_tests(rulescore_tests)

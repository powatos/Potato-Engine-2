# program/HarmonicMotion

# headers added to silence clion warnings
add_executable(HarmonicMotion
	src/main.cpp

	src/CharacterController.cpp
	src/CharacterController.hpp

	src/HarmonicGM.cpp
	src/HarmonicGM.hpp

	src/Actors/Pivot.cpp
	src/Actors/Pivot.hpp
	src/Actors/Rod.cpp
	src/Actors/Rod.hpp

	src/Enums.hpp

	src/Actors/BlockMass.cpp
	src/Actors/BlockMass.hpp

	src/UI/StateDisplay.cpp
	src/UI/StateDisplay.hpp
	src/UI/KeybindsDisplay.cpp
	src/UI/KeybindsDisplay.hpp
	src/Actors/SurfaceBlock.cpp
	src/Actors/SurfaceBlock.hpp
	src/UI/SelectionInfo.cpp
	src/UI/SelectionInfo.hpp
)

target_include_directories(HarmonicMotion PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(HarmonicMotion PRIVATE
	"$<LINK_LIBRARY:WHOLE_ARCHIVE,PotatoEngine2>"
)

ConfigureAssets(HarmonicMotion)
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

	src/Actors/MassType.cpp
	src/Actors/MassType.hpp

	src/UI/StateDisplay.cpp
	src/UI/StateDisplay.hpp
)

target_link_libraries(HarmonicMotion PRIVATE
	"$<LINK_LIBRARY:WHOLE_ARCHIVE,PotatoEngine2>"
)

ConfigureAssets(HarmonicMotion)
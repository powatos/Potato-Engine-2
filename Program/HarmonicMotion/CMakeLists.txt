# program/HarmonicMotion

# headers added to silence clion warnings
add_executable(HarmonicMotion
	src/main.cpp

	src/CharacterController.cpp
	src/CharacterController.hpp

	src/HarmonicGM.cpp
	src/HarmonicGM.hpp
)

target_link_libraries(HarmonicMotion PRIVATE
	"$<LINK_LIBRARY:WHOLE_ARCHIVE,PotatoEngine2>"
)

ConfigureAssets(HarmonicMotion)
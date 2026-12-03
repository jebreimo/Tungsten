//****************************************************************************
// Copyright © 2015 Jan Erik Breimo. All rights reserved.
// Created by Jan Erik Breimo on 2015-01-04.
//
// This file is distributed under the Zero-Clause BSD License.
// License text is included with the source distribution.
//****************************************************************************
#pragma once

#include "Animation/AnimationClip.hpp"
#include "Animation/AnimationPlayer.hpp"
#include "Audio/AudioOutput.hpp"
#include "Audio/Music.hpp"
#include "Audio/SoundSynth.hpp"
#include "Collision2D.hpp"
#include "Color.hpp"
#include "DeviceInfo.hpp"
#include "FixedStepClock.hpp"
#include "Gpu/GpuTypes.hpp"
// Not available in the Emscripten build: the importers need fastgltf and
// tinyobjloader.
#ifndef __EMSCRIPTEN__
    #include "Import/GltfImport.hpp"
    #include "Import/ImportedWireframe.hpp"
    #include "Import/ObjImport.hpp"
#endif
#include "Interaction/OrbitNavigator.hpp"
#include "Model/Model.hpp"
#include "Model/ModelBuilder.hpp"
#include "Rendering/DoubleBuffer.hpp"
#include "Rendering/FontManager.hpp"
#include "Rendering/InfiniteGrid.hpp"
#include "Rendering/ParticleSystem.hpp"
#include "Rendering/RenderPassDescriptor.hpp"
#include "Rendering/Renderer.hpp"
#include "Rendering/SnapshotBuilder.hpp"
#include "Rendering/SpriteSystem.hpp"
#include "Rendering/TextStyle.hpp"
#include "Rendering/TextSystem.hpp"
#include "Resources/BuiltinShaders.hpp"
#include "Resources/ColorMaterials.hpp"
#include "Resources/Material.hpp"
#include "Resources/Mesh.hpp"
#include "Resources/PipelineDescriptor.hpp"
#include "Resources/RenderTarget.hpp"
#include "Resources/ResourceBundle.hpp"
#include "Resources/ResourceManager.hpp"
#include "Resources/ShaderPreprocessor.hpp"
#include "Resources/ShaderProgramBuilder.hpp"
#include "Resources/Texture.hpp"
#include "Resources/VertexArray.hpp"
#include "Resources/VertexLayoutBuilder.hpp"
#include "SceneGraph/CameraComponent.hpp"
#include "SceneGraph/LightComponent.hpp"
#include "SceneGraph/NodeHandle.hpp"
#include "SceneGraph/RenderableComponent.hpp"
#include "SceneGraph/Scene.hpp"
#include "SceneGraph/Skin.hpp"
#include "SceneGraph/TextComponent.hpp"
#include "Sdl/SdlApplication.hpp"
#include "TungstenException.hpp"
#include "YimageGl.hpp"

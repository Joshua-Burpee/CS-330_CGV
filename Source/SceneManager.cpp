///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

/***********************************************************
 *  LoadSceneTextures()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene
 *  rendering
 ***********************************************************/
void SceneManager::LoadSceneTextures()
{
	bool bReturn = false;

	// Load table surface diffuse texture and assign it the tag, "table"
	bReturn = CreateGLTexture("textures/brown_planks_03_diff_4k.jpg", "table");

	// Load coffee container diffuse texture and assign it the tag, "container"
	bReturn = CreateGLTexture("textures/brushed-metal.jpg", "container");

	// Load coffee grounds diffuse texture and assign it the tag, "coffee"
	bReturn = CreateGLTexture("textures/road.jpg", "coffee");

	// Load donut tray diffuse texture with alpha mask and assign it the tag, "grid"
	bReturn = CreateGLTexture("textures/iron-grill.png", "grid");

	// Load donut tray accent diffuse texture and assign it the tag, "accent"
	bReturn = CreateGLTexture("textures/black-metal.jpg", "accent");

	// Load donut main body diffuse texture and assign it the tag, "donut"
	bReturn = CreateGLTexture("textures/donut.jpg", "donut");

	// Load donut frosting diffuse texture and assign it the tag, "frosting"
	bReturn = CreateGLTexture("textures/frosting.jpg", "frosting");

	// Load donut frosting diffuse texture and assign it the tag, "frosting1"
	bReturn = CreateGLTexture("textures/frosting1.jpg", "frosting1");

	// Load donut frosting diffuse texture and assign it the tag, "frosting2"
	bReturn = CreateGLTexture("textures/frosting2.jpg", "frosting2");

	// after the texture image data is loaded into memory, the
	// loaded textures need to be bound to texture slots - there
	// are a total of 16 available slots for scene textures
	BindGLTextures();
}

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  This method is used for configuring the various material
 *  settings for all of the objects within the 3D scene.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	// Configure the shader that is used by liquid material
	OBJECT_MATERIAL liquidMaterial;
	liquidMaterial.diffuseColor = glm::vec3(1.0f, 1.0f, 1.0f);  // Color handled in shaderColor
	liquidMaterial.specularColor = glm::vec3(0.3f, 0.2f, 0.0f);  // Red/Brown specular highlight
	liquidMaterial.shininess = 150.0;  // Relatively shiny to mimic liquid
	liquidMaterial.tag = "liquid";  // Apply tag as an easy reference

	m_objectMaterials.push_back(liquidMaterial);

	// Configure the shader that is used by glass material
	OBJECT_MATERIAL glassMaterial;
	glassMaterial.diffuseColor = glm::vec3(1.0f, 1.0f, 1.0f); // Color handled in shaderColor
	glassMaterial.specularColor = glm::vec3(1.0f, 1.0f, 1.0f);  // Bright white specular highlight
	glassMaterial.shininess = 100.0;  // Relatively shiny
	glassMaterial.tag = "glass";  // Apply tag as an easy reference

	m_objectMaterials.push_back(glassMaterial);

	// Configure the shader that is used by wood material
	OBJECT_MATERIAL woodMaterial;
	woodMaterial.diffuseColor = glm::vec3(0.0f, 0.0f, 0.0f);  // Color multiplier to darken the applied texture
	woodMaterial.specularColor = glm::vec3(1.0f, 1.0f, 1.0f);  // Bright white specular highlight
	woodMaterial.shininess = 1.0;  // Dull and minimal reflection
	woodMaterial.tag = "wood";  // Apply tag as an easy reference

	m_objectMaterials.push_back(woodMaterial);

	// Configure the shader that is used by metal material
	OBJECT_MATERIAL metalMaterial;
	metalMaterial.diffuseColor = glm::vec3(0.2f, 0.2f, 0.2f);  // Dark gray diffuse
	metalMaterial.specularColor = glm::vec3(0.2f, 0.2f, 0.2f);
	metalMaterial.shininess = 5.0;  // Relatively shiny
	metalMaterial.tag = "metal";  // Apply tag as an easy reference

	m_objectMaterials.push_back(metalMaterial);

	// Configure the shader that is used by coffee grounds material
	OBJECT_MATERIAL coffeeMaterial;
	coffeeMaterial.diffuseColor = glm::vec3(0.4f, 0.0f, 0.0f);   
	coffeeMaterial.specularColor = glm::vec3(3.5f, 1.8f, 1.5f);  
	coffeeMaterial.shininess = 1.0;  
	coffeeMaterial.tag = "coffee";  

	m_objectMaterials.push_back(coffeeMaterial);

	// Configure the shader that is used by donut main body material
	OBJECT_MATERIAL donutMaterial;
	donutMaterial.diffuseColor = glm::vec3(0.2f, 0.1f, 0.0f);  // Dark red/brown diffuse
	donutMaterial.specularColor = glm::vec3(1.0f, 1.0f, 1.0f);  
	donutMaterial.shininess = 0.5;
	donutMaterial.tag = "donut"; 

	m_objectMaterials.push_back(donutMaterial);

	// Configure the shader that is used by frosting material
	OBJECT_MATERIAL frostingMaterial;
	frostingMaterial.diffuseColor = glm::vec3(0.1f, 0.0f, 0.0f);
	frostingMaterial.specularColor = glm::vec3(1.0f, 1.0f, 1.0f);
	frostingMaterial.shininess = 1.0;  
	frostingMaterial.tag = "frosting";

	m_objectMaterials.push_back(frostingMaterial);

	// Configure the shader that is used by spoon material
	OBJECT_MATERIAL spoonMaterial;
	spoonMaterial.diffuseColor = glm::vec3(0.4f, 0.4f, 0.4f);  // Gray
	spoonMaterial.specularColor = glm::vec3(0.6f, 0.6f, 0.6f);
	spoonMaterial.shininess = 5.0;  // Relatively shiny
	spoonMaterial.tag = "spoon";  // Apply tag as an easy reference

	m_objectMaterials.push_back(spoonMaterial);
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is called to add and configure the light
 *  sources for the 3D scene.  There are up to 4 light sources.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// this line of code is NEEDED for telling the shaders to render 
	// the 3D scene with custom lighting - to use the default rendered 
	// lighting then comment out the following line
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// Ambient lighting is relatively dark
	m_pShaderManager->setVec3Value("globalAmbientColor", 0.18, 0.16, 0.16);

	// Main light (possibly sunlight through a window) incoming from the right of the image
	m_pShaderManager->setVec3Value("lightSources[0].position", 20.0f, 3.0f, 0.0f);  // "Right" offset relative to initial camera position TODO 20.0f, 1.0f, -3.0f
	m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", 1.0f, 1.0f, 1.0f);  // White light (sunlight)
	m_pShaderManager->setVec3Value("lightSources[0].specularColor", 1.0f, 1.0f, 1.0f);  // White highlight
	m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 4.0f);  // Wide spread to cover most of right side of table
	m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.7f);  // Relatively intense, focused specular highlight

	// Faint overhead light
	m_pShaderManager->setVec3Value("lightSources[1].position", -6.0f, 5.0f, -6.0f);  // Almost centered over table
	m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", 1.0f, 0.8f, 0.6f);  // Red/orange hue similar to incandescent bulbs
	m_pShaderManager->setVec3Value("lightSources[1].specularColor", 1.0f, 0.8f, 0.6f);  // Red/orange highlight
	m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 8.0f);  // Wide spread 
	m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.4f);  // Low intensity highlight
}


/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{

	// Load the texture image files for the textures applied
	// to objects in the 3D scene
	LoadSceneTextures();
	
	// Define the materials that will be used for the objects
	// in the 3D scene
	DefineObjectMaterials();

	// Add and define the light sources for the 3D scene
	SetupSceneLights();

	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadExtraTorusMesh1(0.01);
	m_basicMeshes->LoadExtraTorusMesh2(0.5);
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadTorusMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
}

// Defines the function that renders the user-supplied 3D primitive (shape) when called
// Description: DrawPrimitive(Primitive's Scale, Primitive's Position, Primitive's Rotation, 
// Primitive's Color + alpha, Primitive's shape, Primitive's material tag, Use material texture?,
// Material's texture tag, Texture UV values)
void SceneManager::DrawPrimitive(
	glm::vec3 scaleXYZ,
	glm::vec3 positionXYZ,
	glm::vec3 rotationXYZ,
	glm::vec4 color,
	PrimType shape,
	std::string material,
	bool bUseTexture,
	std::string texture,
	glm::vec2 UV)
{
	// Split color into separate float values so they are compatible with function, SetShaderColor()
	float r = color[0];
	float g = color[1];
	float b = color[2];
	float a = color[3];

	// Split rotationXYZ into separate float values so they are compatible with function, SetTransformations()
	float XrotationDegrees = rotationXYZ[0];
	float YrotationDegrees = rotationXYZ[1];
	float ZrotationDegrees = rotationXYZ[2];

	// Call function to set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Call function to set the color values into the shader
	SetShaderColor(r, g, b, a);

	// Separate UV vec2 into float values to be used in function, SetTextureUVScale(), and apply texture to the primitive
	if (bUseTexture) {
		float U = UV[0];
		float V = UV[1];
		SetShaderTexture(texture);
		SetTextureUVScale(U, V);
	}

	// Call function to apply the material to the primitive
	SetShaderMaterial(material);

	// Switch on shape type and draw that shape by calling its respective function (i.e. Calling DrawPlaneMesh() draws a plane within the scene)
	switch (shape) {
	case PrimType::Plane:
		m_basicMeshes->DrawPlaneMesh();
		break;
	case PrimType::Box:
		m_basicMeshes->DrawBoxMesh();
		break;
	case PrimType::Cylinder:
		m_basicMeshes->DrawCylinderMesh();
		break;
	case PrimType::Sphere:
		m_basicMeshes->DrawSphereMesh();
		break;
	case PrimType::Cone:
		m_basicMeshes->DrawConeMesh();
		break;
	case PrimType::Pyramid:
		m_basicMeshes->DrawPyramid4Mesh();
		break;
	case PrimType::TorusThin:
		m_basicMeshes->DrawExtraTorusMesh1();
		break;
	case PrimType::TorusNorm:
		m_basicMeshes->DrawTorusMesh();
		break;
	case PrimType::TorusThick:
		m_basicMeshes->DrawExtraTorusMesh2();
		break;
	case PrimType::TaperedCylinder:
		m_basicMeshes->DrawTaperedCylinderMesh();
		break;
	default:
		std::cout << "Bad shape: Use Plane, Box, Cylinder, Sphere, Cone, Torus, or Pyramid";
	}
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	
	// **** Opaque objects ****
	// Call DrawPrimitive() function to render each desired shape
	// Draws the plane that serves as the "floor" that grounds each object
	DrawPrimitive(
		glm::vec3(10.0f, 1.0f, 20.0f),  // Rectangular, non-uniform scaling
		glm::vec3(0.0f, 0.0f, 0.0f),  // Centered at origin
		glm::vec3(0.0f, 75.0f, 0.0f),  // Rotated such that planks do not run perpendicular to camera's initial view direction
		glm::vec4(0.2f, 0.2f, 0.2f, 1.0f),  // Texture and material diffuse handle color
		Plane,  // Primitive type
		"wood",  // Table surface uses wood material with tag, "wood"
		true,  // Table uses a texture
		"table",  // Table texture's tag
		glm::vec2(1.75, 1.0));  // Non-uniform texture tiling to increase number of planks in the scene

	// Coffee container main body
	DrawPrimitive(
		glm::vec3(1.0f, 1.8f, 1.0f),
		glm::vec3(1.0f, 0.0f, 1.0f),
		glm::vec3(0.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		Cylinder,
		"metal",  // Coffee container uses metal material with tag, "metal"
		true,
		"container",
		glm::vec2(0.5, 0.5));  // Half UV scale to increase pattern appearance

	// Coffee container lid main body
	DrawPrimitive(
		glm::vec3(1.05f, 0.4f, 1.05f),
		glm::vec3(-1.8f, 0.0f, 1.3f),
		glm::vec3(0.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		Cylinder,
		"metal",
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Coffee container lid lower rim
	DrawPrimitive(
		glm::vec3(0.95f, 0.95f, 0.2f),
		glm::vec3(-1.8f, 0.0f, 1.3f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TorusNorm,
		"metal",
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Coffee container lid upper rim
	DrawPrimitive(
		glm::vec3(0.9f, 0.9f, 0.3f),
		glm::vec3(-1.8f, 0.15f, 1.3f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TorusNorm,
		"metal",
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Coffee container lid top accent
	DrawPrimitive(
		glm::vec3(0.87f, 0.87f, 0.15f),
		glm::vec3(-1.8f, 0.4f, 1.3f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TorusNorm,
		"metal",
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Coffee grounds
	DrawPrimitive(
		glm::vec3(0.99f, 0.1f, 0.99f),
		glm::vec3(1.0f, 2.0f, 1.0f),
		glm::vec3(180.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		Cylinder,
		"coffee",  // Coffee grounds uses coffee material with tag, "coffee"
		true,
		"coffee",
		glm::vec2(1.0, 1.0));

	// Coffee container top 
	DrawPrimitive(
		glm::vec3(1.0f, 1.0f, 20.0f),
		glm::vec3(1.0f, 2.0f, 1.0f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TorusThin,  // Thin torus is used to create thin, hollow cavity 
		"metal",
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Coffee container top, lower rim
	DrawPrimitive(
		glm::vec3(0.86f, 0.86f, 0.2f),
		glm::vec3(1.0f, 1.8f, 1.0f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TorusNorm,
		"metal",
		true,
		"container",
		glm::vec2(0.5, 0.5));
	
	// Coffee container top, upper rim
	DrawPrimitive(
		glm::vec3(1.01f, 1.01f, 2.0f),
		glm::vec3(1.0f, 2.2f, 1.0f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TorusThin,
		"metal",
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Coffee container top thread 1
	DrawPrimitive(
		glm::vec3(1.02f, 1.02f, 2.0f),
		glm::vec3(1.0f, 2.0f, 1.0f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TorusThin,
		"metal",
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Coffee container top thread 2
	DrawPrimitive(
		glm::vec3(1.02f, 1.02f, 2.0f),
		glm::vec3(1.0f, 1.9f, 1.0f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TorusThin,
		"metal",
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Donut tray accent 1
	DrawPrimitive(
		glm::vec3(2.9f, 1.0f, 0.09f),
		glm::vec3(-1.0f, 0.26f, 6.5f),
		glm::vec3(0.0f, -10.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Plane,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut tray accent 2
	DrawPrimitive(
		glm::vec3(2.4f, 1.0f, 0.12f),
		glm::vec3(-1.0f, 0.26f, 6.5f),
		glm::vec3(0.0f, -100.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Plane,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut tray accent 3 (center)
	DrawPrimitive(
		glm::vec3(0.4f, 1.0f, 0.4f),
		glm::vec3(-1.0f, 0.26f, 6.5f),
		glm::vec3(0.0f, -145.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Plane,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut tray accent 4 (left)
	DrawPrimitive(
		glm::vec3(2.45f, 1.0f, 0.12f),
		glm::vec3(-3.85f, 0.26f, 6.0f),
		glm::vec3(0.0f, -100.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Plane,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut tray accent 5 (right)
	DrawPrimitive(
		glm::vec3(2.45f, 1.0f, 0.12f),
		glm::vec3(1.90f, 0.26f, 7.0f),
		glm::vec3(0.0f, -100.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Plane,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut tray accent 6 (rear)
	DrawPrimitive(
		glm::vec3(2.9f, 1.0f, 0.12f),
		glm::vec3(-0.5f, 0.26f, 4.25f),
		glm::vec3(0.0f, -10.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Plane,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut tray accent 6 (front)
	DrawPrimitive(
		glm::vec3(2.9f, 1.0f, 0.12f),
		glm::vec3(-1.35f, 0.26f, 8.8f),
		glm::vec3(0.0f, -10.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Plane,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut tray foot 1 (front-left)
	DrawPrimitive(
		glm::vec3(0.7f, 0.3f, 0.7f),
		glm::vec3(-4.125f, 0.15f, 8.2f),
		glm::vec3(0.0f, -100.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Box,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut tray foot 2 (front-right)
	DrawPrimitive(
		glm::vec3(0.7f, 0.3f, 0.7f),
		glm::vec3(1.4f, 0.15f, 9.2f),
		glm::vec3(0.0f, -100.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Box,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));


	// Donut tray foot 3 (rear-right)
	DrawPrimitive(
		glm::vec3(0.7f, 0.3f, 0.7f),
		glm::vec3(2.2f, 0.15f, 4.75f),
		glm::vec3(0.0f, -100.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Box,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut tray foot 4 (rear-left)
	DrawPrimitive(
		glm::vec3(0.7f, 0.3f, 0.7f),
		glm::vec3(-3.35f, 0.15f, 3.8f),
		glm::vec3(0.0f, -100.0f, 0.0f),
		glm::vec4(0.15f, 0.15f, 0.15f, 1.0f),
		Box,
		"metal",
		true,
		"accent",
		glm::vec2(1.0, 1.0));

	// Donut 1 main body (rear-right)
	DrawPrimitive(
		glm::vec3(0.7f, 0.7f, 0.5f),
		glm::vec3(1.25f, 0.5f, 5.85f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(0.1f, 0.1f, 0.1f, 1.0f),
		TorusThick,
		"donut",
		true,
		"donut",
		glm::vec2(1.0, 1.0));

	// Donut 1 frosting (rear-right)
	DrawPrimitive(
		glm::vec3(0.68f, 0.68f, 0.5f),
		glm::vec3(1.25f, 0.6f, 5.85f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(0.1f, 0.0f, 0.0f, 1.0f),
		TorusThick,
		"frosting",
		false,
		"",
		glm::vec2(0.0f));

	// Donut 2 main body (rear-left)
	DrawPrimitive(
		glm::vec3(0.75f, 0.75f, 0.5f),
		glm::vec3(-1.25f, 0.5f, 5.5f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(0.1f, 0.1f, 0.1f, 1.0f),
		TorusThick,
		"donut",
		true,
		"donut",
		glm::vec2(1.0, 1.0));

	// Donut 2 frosting (rear-left)
	DrawPrimitive(
		glm::vec3(0.73f, 0.73f, 0.5f),
		glm::vec3(-1.25f, 0.6f, 5.5f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(0.1f, 0.0f, 0.0f, 1.0f),
		TorusThick,
		"frosting",
		true,
		"frosting",
		glm::vec2(2.0, 2.0));

	// Donut 3 main body (front-left)
	DrawPrimitive(
		glm::vec3(0.65f, 0.65f, 0.5f),
		glm::vec3(-2.3f, 0.5f, 7.7f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(0.1f, 0.1f, 0.1f, 1.0f),
		TorusThick,
		"donut",
		true,
		"donut",
		glm::vec2(1.0, 1.0));

	// Donut 3 frosting (front-left)
	DrawPrimitive(
		glm::vec3(0.63f, 0.63f, 0.5f),
		glm::vec3(-2.3f, 0.6f, 7.7f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(0.1f, 0.0f, 0.0f, 1.0f),
		TorusThick,
		"frosting",
		true,
		"frosting1",
		glm::vec2(2.0, 2.0));

	// Donut 4 main body (front-right)
	DrawPrimitive(
		glm::vec3(0.6f, 0.6f, 0.5f),
		glm::vec3(-0.2f, 0.5f, 8.0f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(0.1f, 0.1f, 0.1f, 1.0f),
		TorusThick,
		"donut",
		true,
		"donut",
		glm::vec2(1.0, 1.0));

	// Donut 4 frosting (front-right)
	DrawPrimitive(
		glm::vec3(0.58f, 0.58f, 0.5f),
		glm::vec3(-0.2f, 0.6f, 8.0f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(0.1f, 0.0f, 0.0f, 1.0f),
		TorusThick,
		"frosting",
		true,
		"frosting2",
		glm::vec2(0.5, 0.5));

	// Spoon head
	DrawPrimitive(
		glm::vec3(0.5f, 0.05f, 0.3f),
		glm::vec3(0.0f, 0.05f, 3.0f),
		glm::vec3(180.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		Cylinder,
		"spoon", 
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Spoon handle
	DrawPrimitive(
		glm::vec3(0.03f, 2.3f, 0.125f),
		glm::vec3(-2.77f, 0.1f, 3.0f),
		glm::vec3(0.0f, 0.0f, -91.25f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TaperedCylinder,
		"spoon",  
		true,
		"container",
		glm::vec2(0.5, 0.5));

	// Spoon rim
	DrawPrimitive(
		glm::vec3(0.5f, 0.3f, 7.0f),
		glm::vec3(0.0f, 0.07f, 3.0f),
		glm::vec3(90.0f, 0.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		TorusThin,  // Thin torus is used to create thin, hollow cavity 
		"spoon",
		true,
		"container",
		glm::vec2(0.5, 0.5));
	
	// **** Translucent objects ****
	// Donut tray main body
	DrawPrimitive(
		glm::vec3(3.0f, 1.0f, 2.5f),
		glm::vec3(-1.0f, 0.25f, 6.5f),
		glm::vec3(0.0f, -10.0f, 0.0f),
		glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
		Plane,
		"metal",
		true,
		"grid",  // Texture with alpha mask that produces grid-like appearance
		glm::vec2(2.0, 2.0));  // Increase tiling to decrease distance b/t grid lines; fill voids with accents

	// Liquid coffee within coffee mug
	DrawPrimitive(
		glm::vec3(0.96f, 1.4f, 0.96f),
		glm::vec3(3.0f, 0.25f, 3.5f),  // Right and further away from origin
		glm::vec3(0.0f, 0.0f, 0.0f),
		glm::vec4(0.05f, 0.02f, 0.0f, 0.97f),  // Dark red/brown hue and just slightly translucent
		Cylinder,
		"liquid",  // Liquid's material uses tag, "liquid"
	    false,  // Does not use a texture
		"", 
		glm::vec2(0.0f));

	// Coffee mug main body
	DrawPrimitive(
		glm::vec3(1.0f, 1.75f, 1.0f),  // Slightly larger than the liquid coffee
		glm::vec3(3.0f, 0.25f, 3.5f), 
		glm::vec3(0.0f, 0.0f, 0.0f), 
		glm::vec4(0.3f, 0.45f, 0.5f, 0.25f),  // Slightly blue and almost transparent
		Cylinder, 
		"glass",  // Coffee mug's material uses tag, "glass"
		false, 
		"", 
		glm::vec2(0.0f));

	// Coffee mug bottom
	DrawPrimitive(
		glm::vec3(0.95f, 0.25f, 0.95f), 
		glm::vec3(3.0f, 0.0f, 3.5f), 
		glm::vec3(0.0f, 0.0f, 0.0f), 
		glm::vec4(0.3f, 0.45f, 0.5f, 0.25f),
		Cylinder, 
		"glass", 
		false, 
		"", 
		glm::vec2(0.0f));

	// Coffee mug handle
	DrawPrimitive(
		glm::vec3(0.5f, 0.6f, 0.7f), 
		glm::vec3(4.15f, 1.15f, 4.0f), 
		glm::vec3(0.0f, -23.5f, 0.0f), 
		glm::vec4(0.3f, 0.45f, 0.5f, 0.25f),
		TorusNorm, 
		"glass", 
		false, 
		"", 
		glm::vec2(0.0f));
}

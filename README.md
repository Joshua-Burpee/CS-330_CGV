# CS-330_CGV
Computer Graphics and Visualization

* How do I approach designing software?
  * What design process did you follow for your project work?\
    As with most of my work in 3D development, I started with lighting, a grounding plane, and a single object, each with a base color of white. My process typically involves lighting setup first. Doing it that way allows me to establish the desired ambient and diffuse lighting color/intensity first and then making micro-adjustments to the materials of each object to achieve the desired look. 
  * How could tactics from your design approach be applied in future work?\
    In my current and future work, before making adjustments to material parameters of objects, I will ensure lighting is setup first using a calibration cube (color/PBR cube) as a guide. 
* How do I approach developing programs?
  * How did iteration factor into your development?\
    Development was highly iterative and required multiple attempts to transform objects to the desired location/orientation/scale relative to the reference 2D image. My workflow typically involved transforming one object at a time without use of any shaders/textures as this requires more time to render. I would first adjust scale for the object, then adjust orientation, and finally move it into position gradually making fine adjustments to its position vector. This was repeated for each object until their relative positions were nearly identical to the sample image.  
  * How has your approach to developing code evolved throughout the milestones, which led you to the project’s completion?\
    Initially, code repetition was a problem especially during the process of applying materials, textures, transformations, etc., to each object. Not long after working on a few objects, I decided to incorporate several functions to assist with a more modular/compact workflow. 

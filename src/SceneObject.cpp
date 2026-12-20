/*
 *  SceneObject.cpp
 *
 *  Created on: 2014/10/19
 *      Author: Dimitri Kourkoulis
 *     License: BSD 3-Clause License (see LICENSE file)
 */

#include "SceneObject.hpp"
#include <exception>
#include <utility>

namespace small3d {

  uint64_t SceneObject::getNumPoses() {

    if (skeletal) {
      return this->models[0]->getNumPoses();
    }
    else {
      return this->models.size();
    }

  }

  void SceneObject::init(const std::string& name, const uint32_t boundingBoxSubdivisions) {

    this->name = name;
    animating = false;
    framesWaited = 0;
    frameDelay = 1;

    boundingBoxSet = std::make_shared<BoundingBoxSet>(this->models[0]->vertexData, this->models[0]->getOriginalScale(), boundingBoxSubdivisions);

    currentPose = 0;
  }

  SceneObject::SceneObject(const std::string& name, const Model& model, const uint32_t boundingBoxSubdivisions) {
    initLogger();
    skeletal = true;
    this->models.push_back(std::make_shared<Model>(model));
    init(name, boundingBoxSubdivisions);
  }

  SceneObject::SceneObject(const std::string& name, Model&& model, const uint32_t boundingBoxSubdivisions) {
    initLogger();
    skeletal = true;
    this->models.push_back(std::make_shared<Model>(std::move(model)));
    init(name, boundingBoxSubdivisions);
  }

  SceneObject::SceneObject(const std::string& name, const std::vector<std::shared_ptr<Model>>& models,
    const uint32_t boundingBoxSubdivisions) {
    initLogger();
    skeletal = false;
    this->models = models;
    init(name, boundingBoxSubdivisions);
  }

  Model& SceneObject::getModel() {
    if (skeletal) {
      return *models[0];
    }
    else {
      return *models[currentPose];
    }
  }

  uint64_t SceneObject::getCurrentPose() {
    if (skeletal) {
      return currentPose;
    }
    else {
      return 0;
    }
  }

  void SceneObject::setAnimation(uint32_t animationIdx) {
    if (!skeletal) {
      throw std::runtime_error("Cannot select animation for non-skeletal object.");
    }

    if (animationIdx >= models[0]->getNumAnimations()) {
      throw std::runtime_error("Cannot select animation index " + std::to_string(animationIdx) + ". Index too large.");
    }

    models[0]->setAnimation(animationIdx);
    currentPose = 0;

  }

  std::vector<Model> SceneObject::getBoundingBoxSetModels() {
    return boundingBoxSet->getModels();
  }

  std::vector<BoundingBoxSet::extremes>& SceneObject::getBoundingBoxSetExtremes() {
    return boundingBoxSet->boxExtremes;
  }

  const std::string& SceneObject::getName() const {
    return name;
  }

  void SceneObject::setRotation(const Vec3& rotation) {
    rotationByMatrix = false;
    this->rotationXYZ = rotation;
    this->transformation = small3d::rotate(Mat4(1.0f), rotation.y, Vec3(0.0f, 1.0f, 0.0f)) *
      small3d::rotate(Mat4(1.0f), rotation.x, Vec3(1.0f, 0.0f, 0.0f)) *
      small3d::rotate(Mat4(1.0f), rotation.z, Vec3(0.0f, 0.0f, 1.0f));
  }

  void SceneObject::rotate(const Vec3& rotation) {
    if (rotationByMatrix) {
      throw std::runtime_error("Attempted x, y, z representation rotation, while having set the initial rotation by matrix.");
    }
    else {
      this->rotationXYZ += rotation;
      this->transformation = small3d::rotate(Mat4(1.0f), this->rotationXYZ.y, Vec3(0.0f, 1.0f, 0.0f)) *
        small3d::rotate(Mat4(1.0f), this->rotationXYZ.x, Vec3(1.0f, 0.0f, 0.0f)) *
        small3d::rotate(Mat4(1.0f), this->rotationXYZ.z, Vec3(0.0f, 0.0f, 1.0f));
    }
  }

  void SceneObject::setTransformation(const Mat4& rotation) {
    this->transformation = rotation;
    rotationByMatrix = true;
    this->rotationXYZ = Vec3(0.0f);
  }

  const Vec3 SceneObject::getOrientation() const {
    auto orientationVec4 = this->transformation * Vec4(0.0f, 0.0f, -1.0f, 1.0f);
    return Vec3(orientationVec4.x, orientationVec4.y, orientationVec4.z);
  }

  const Mat4& SceneObject::getTransformation() const {
    return this->transformation;
  }

  const Vec3& SceneObject::getRotationXYZ() const {
    if (rotationByMatrix) {
      throw std::runtime_error("Attempted x, y, z representation rotation retrieval. This cannot be done if the setTransformation function has been used on the object.");
    }
    return this->rotationXYZ;
  }

  void SceneObject::startAnimating(bool repeat) {
    animating = true;
    repeatAnimation = repeat;
    framesWaited = 0;
  }

  void SceneObject::stopAnimating() {
    animating = false;
    framesWaited = 0;
  }

  void SceneObject::resetAnimation() {
    currentPose = 0;
  }

  void SceneObject::setFrameDelay(const int delay) {
    this->frameDelay = delay;
  }

  void SceneObject::animate() {
    if (animating) {
      ++framesWaited;
      if (framesWaited == frameDelay) {
        framesWaited = 0;
        ++currentPose;
        if (currentPose >= getNumPoses()) {
          currentPose = 0;
          if (!repeatAnimation) {
            stopAnimating();
          }
        }
      }
    }
  }

  bool SceneObject::contains(const Vec3& point) const {
    if (boundingBoxSet->vertices.size() == 0) {
      throw std::runtime_error("No bounding boxes have been provided for " +
        name +
        ", so collision detection is not enabled.");
    }
    return boundingBoxSet->contains(point, this->position, this->getTransformation());
  }

  bool SceneObject::containsCorners(const SceneObject& otherObject) const {
    if (boundingBoxSet->vertices.size() == 0) {
      throw std::runtime_error("No bounding boxes have been provided for " +
        name +
        ", so collision detection is not enabled.");
    }

    if (otherObject.boundingBoxSet->vertices.size() == 0) {
      throw std::runtime_error("No bounding boxes have been provided for " +
        otherObject.name +
        ", so collision detection is not enabled.");
    }

    return boundingBoxSet->containsCorners(*otherObject.boundingBoxSet, this->position,
      this->transformation, otherObject.position,
      otherObject.transformation);
  }

}

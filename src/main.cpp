#include <QApplication>

#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>

#include <Qt3DRender/QCamera>
#include <Qt3DRender/QDirectionalLight>

#include <Qt3DExtras/qforwardrenderer.h>
#include <Qt3DExtras/QOrbitCameraController>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/QCuboidMesh>

#include <QPropertyAnimation>

int main(int argc, char** argv)
{
    QApplication app(argc, argv);

    auto* view = new Qt3DExtras::Qt3DWindow();
    view->defaultFrameGraph()->setClearColor(QColor(30, 30, 30));
    view->resize(800, 600);
    view->show();

    auto* rootEntity = new Qt3DCore::QEntity();

    auto* camera = view->camera();
    camera->lens()->setPerspectiveProjection(45.0f, 16.f / 9.f, 0.1f, 1000.f);
    camera->setPosition(QVector3D(0, 0, 10));
    camera->setViewCenter(QVector3D(0, 0, 0));

    auto* camController = new Qt3DExtras::QOrbitCameraController(rootEntity);
    camController->setCamera(camera);
    camController->setLinearSpeed(50.0f);
    camController->setLookSpeed(180.0f);
    camController->setZoomInLimit(2.0f);

    auto* lightEntity = new Qt3DCore::QEntity(rootEntity);
    auto* light = new Qt3DRender::QDirectionalLight(lightEntity);
    light->setWorldDirection(QVector3D(-1, 1, -1));
    light->setColor(Qt::white);
    light->setIntensity(1.5f);
    lightEntity->addComponent(light);

    auto* cubeEntity = new Qt3DCore::QEntity(rootEntity);

    auto* cubeMesh = new Qt3DExtras::QCuboidMesh();
    auto* cubeMaterial = new Qt3DExtras::QPhongMaterial();
    cubeMaterial->setDiffuse(QColor(200, 80, 80));

    auto* cubeTransform = new Qt3DCore::QTransform();
    cubeTransform->setScale(2.0f);

    cubeEntity->addComponent(cubeMesh);
    cubeEntity->addComponent(cubeMaterial);
    cubeEntity->addComponent(cubeTransform);

    auto* anim = new QPropertyAnimation(cubeTransform);
    anim->setTargetObject(cubeTransform);
    anim->setPropertyName("rotationY");
    anim->setStartValue(0.0f);
    anim->setEndValue(360.0f);
    anim->setDuration(5000);
    anim->setLoopCount(-1);
    anim->start();

    view->setRootEntity(rootEntity);

    return app.exec();
}

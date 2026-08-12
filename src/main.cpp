#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include <osg/ArgumentParser>
#include <osg/Group>
#include <osgDB/ReadFile>
#include <osgGA/GUIEventHandler>
#include <osgUtil/LineSegmentIntersector>
#include <osgViewer/Viewer>

#include <osgEarth/EarthManipulator>
#include <osgEarth/GLUtils>
#include <osgEarth/MapNode>
#include <osgEarth/Notify>
#include <osgEarth/TerrainEngineNode>
#include <osgEarth/Viewpoint>
#include <osgEarthCesium/CesiumIon>
#include <osgEarthCesium/CesiumCreditsNode>
#include <osgEarthCesium/CesiumTilesetNode>
#include <osgEarthCesium/Context>
#include <osgEarthCesium/Settings>

namespace {

struct Options {
    std::string earth_file = "google-photorealistic.earth";
    double longitude = -122.08409;
    double latitude = 37.42207;
    double altitude = 0.0;
    double heading = 0.0;
    double pitch = -45.0;
    double range = 1500.0;
    double maximum_screen_space_error = 32.0;
    double mouse_speed = 0.35;
    double wheel_speed = 0.15;
};

void print_usage(const char* program) {
    std::cout
        << "Usage: " << program << " [options]\n"
        << "\n"
        << "Options:\n"
        << "  --earth FILE       .earth file (default: google-photorealistic.earth)\n"
        << "  --lon DEGREES      Viewpoint longitude\n"
        << "  --lat DEGREES      Viewpoint latitude\n"
        << "  --alt METERS       Viewpoint altitude\n"
        << "  --heading DEGREES  Camera heading\n"
        << "  --pitch DEGREES    Camera pitch (default: -45)\n"
        << "  --range METERS     Camera distance from focal point\n"
        << "  --sse PIXELS       LOD threshold (default: 32; larger loads less detail)\n"
        << "  --mouse-speed N    Drag sensitivity (default: 0.35)\n"
        << "  --wheel-speed N    Wheel zoom sensitivity (default: 0.15)\n"
        << "  -h, --help         Show this help\n";
}

bool read_double(int& index, int argc, char** argv, double& value) {
    if (index + 1 >= argc) return false;
    try {
        value = std::stod(argv[++index]);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parse_options(int argc, char** argv, Options& options) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            std::exit(0);
        } else if (arg == "--earth" && i + 1 < argc) {
            options.earth_file = argv[++i];
        } else if (arg == "--lon") {
            if (!read_double(i, argc, argv, options.longitude)) return false;
        } else if (arg == "--lat") {
            if (!read_double(i, argc, argv, options.latitude)) return false;
        } else if (arg == "--alt") {
            if (!read_double(i, argc, argv, options.altitude)) return false;
        } else if (arg == "--heading") {
            if (!read_double(i, argc, argv, options.heading)) return false;
        } else if (arg == "--pitch") {
            if (!read_double(i, argc, argv, options.pitch)) return false;
        } else if (arg == "--range") {
            if (!read_double(i, argc, argv, options.range)) return false;
        } else if (arg == "--sse") {
            if (!read_double(i, argc, argv, options.maximum_screen_space_error) ||
                options.maximum_screen_space_error <= 0.0) return false;
        } else if (arg == "--mouse-speed") {
            if (!read_double(i, argc, argv, options.mouse_speed) ||
                options.mouse_speed <= 0.0) return false;
        } else if (arg == "--wheel-speed") {
            if (!read_double(i, argc, argv, options.wheel_speed) ||
                options.wheel_speed <= 0.0) return false;
        } else {
            std::cerr << "Unknown or incomplete option: " << arg << '\n';
            return false;
        }
    }
    return true;
}

class MouseSurfaceFocusHandler : public osgGA::GUIEventHandler {
public:
    MouseSurfaceFocusHandler(
        osgEarth::Util::EarthManipulator* manipulator,
        osgEarth::MapNode* map_node,
        osg::Node* tiles)
        : manipulator_(manipulator), map_node_(map_node), tiles_(tiles) {}

    bool handle(
        const osgGA::GUIEventAdapter& event,
        osgGA::GUIActionAdapter& action) override {
        const bool right_push =
            event.getEventType() == osgGA::GUIEventAdapter::PUSH &&
            (event.getButtonMask() & osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON);
        if (!right_push) return false;

        auto* view = dynamic_cast<osgViewer::View*>(&action);
        if (view == nullptr) return false;

        osgUtil::LineSegmentIntersector::Intersections intersections;
        if (!view->computeIntersections(event.getX(), event.getY(), intersections)) {
            return false;
        }

        for (const auto& intersection : intersections) {
            bool belongs_to_tiles = false;
            for (osg::Node* node : intersection.nodePath) {
                if (node == tiles_.get()) {
                    belongs_to_tiles = true;
                    break;
                }
            }
            if (!belongs_to_tiles) continue;

            osgEarth::GeoPoint focal;
            if (!focal.fromWorld(
                    map_node_->getMapSRS(), intersection.getWorldIntersectPoint())) {
                return false;
            }

            osgEarth::Viewpoint viewpoint = manipulator_->getViewpoint();
            viewpoint.setFocalPoint(focal);
            viewpoint.setRange(osgEarth::Distance(
                manipulator_->getDistance(), osgEarth::Units::METERS));
            manipulator_->setViewpoint(viewpoint, 0.0);
            break;
        }

        // Allow EarthManipulator to process the same right-drag/wheel event.
        return false;
    }

private:
    osg::observer_ptr<osgEarth::Util::EarthManipulator> manipulator_;
    osg::observer_ptr<osgEarth::MapNode> map_node_;
    osg::observer_ptr<osg::Node> tiles_;
};

}  // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parse_options(argc, argv, options)) {
        print_usage(argv[0]);
        return 2;
    }
    if (options.pitch < -90.0 || options.pitch > 0.0) {
        std::cerr << "Pitch must be between -90 and 0 degrees.\n";
        return 2;
    }

    const char* ion_token = std::getenv("OSGEARTH_CESIUM_KEY");
    if (ion_token == nullptr || ion_token[0] == '\0') {
        // Compatibility with the variable name used by older osgEarth docs.
        ion_token = std::getenv("OSGEARTH_CESIUMION_KEY");
        if (ion_token != nullptr && ion_token[0] != '\0') {
            setenv("OSGEARTH_CESIUM_KEY", ion_token, 0);
        }
    }
    if (ion_token == nullptr || ion_token[0] == '\0') {
        std::cerr
            << "OSGEARTH_CESIUM_KEY is not set.\n"
            << "Export a Cesium ion access token before starting the demo.\n";
        return 2;
    }

    if (!std::filesystem::exists(options.earth_file)) {
        std::cerr << "Earth file not found: " << options.earth_file << '\n';
        return 2;
    }

    osgEarth::initialize();
    osgEarth::setNotifyLevel(osg::INFO);

    osg::ref_ptr<osg::Node> map = osgDB::readNodeFile(options.earth_file);
    if (!map.valid()) {
        std::cerr
            << "Failed to load " << options.earth_file << ".\n"
            << "Check that osgEarth was built with the Cesium nodekit and that "
               "the ion token can access asset 2275207.\n";
        return 1;
    }

    osgEarth::MapNode* map_node = osgEarth::MapNode::findMapNode(map.get());
    if (map_node == nullptr) {
        std::cerr << "The earth file did not create an osgEarth MapNode.\n";
        return 1;
    }

    osgViewer::Viewer viewer;
    viewer.setRealizeOperation(new osgEarth::GL3RealizeOperation());
    viewer.setUpViewInWindow(100, 100, 1280, 720);

    osg::ref_ptr<osg::Group> root = new osg::Group;

    // Keep MapNode's geocentric rendering state, but suppress its untextured
    // default terrain. Cesium tiles need to live under MapNode's layer group
    // in order to inherit the required ECEF/PBR shader state.
    root->addChild(map.get());
    osg::ref_ptr<osgEarth::Cesium::CesiumTilesetNode> google_tiles =
        new osgEarth::Cesium::CesiumTilesetNode(
            2275207u,
            "https://api.cesium.com/",
            ion_token,
            static_cast<float>(options.maximum_screen_space_error));
    // Do not replace an already-renderable parent until every required child
    // is ready. Failed or slow high-detail requests therefore retain the best
    // available parent instead of exposing the purple clear color.
    google_tiles->setForbidHoles(true);
    map_node->getLayerNodeGroup()->addChild(google_tiles.get());

    // MapNode's terrain engine is wrapped by a StickyGroup and one or more
    // terrain decorators. Masking only TerrainEngine::getNode() is therefore
    // insufficient (and the decorator may rebuild its branch). At the direct
    // MapNode level, keep only the layer group that contains Google Tiles and
    // suppress the complete default-terrain branch.
    osg::Group* layer_group = map_node->getLayerNodeGroup();
    for (unsigned int i = 0; i < map_node->getNumChildren(); ++i) {
        osg::Node* child = map_node->getChild(i);
        if (child != layer_group) {
            child->setNodeMask(0u);
        }
    }

    // Google requires credits for the tiles currently visible in the viewport.
    osgEarth::Cesium::Context* cesium_context =
        osgEarth::Cesium::CesiumIon::instance().getContext("https://api.cesium.com/");
    osg::ref_ptr<osgEarth::Cesium::CesiumCreditsNode> credits =
        new osgEarth::Cesium::CesiumCreditsNode(
            &viewer, cesium_context->creditSystem.get());
    root->addChild(credits.get());
    viewer.setSceneData(root.get());

    osg::ref_ptr<osgEarth::Util::EarthManipulator> manipulator =
        new osgEarth::Util::EarthManipulator;
    manipulator->setNode(map_node);

    auto* camera_settings = manipulator->getSettings();
    camera_settings->setMouseSensitivity(options.mouse_speed);
    camera_settings->setScrollSensitivity(options.wheel_speed);
    camera_settings->setThrowingEnabled(false);
    camera_settings->setMinMaxPitch(-90.0, 0.0);
    // Wheel zoom changes only the distance to the current focal center. It
    // must not retarget the camera to the position under the mouse cursor.
    camera_settings->setZoomToMouse(false);
    camera_settings->setMinMaxDistance(
        10.0, camera_settings->getMaxDistance());

    osgEarth::Util::EarthManipulator::ActionOptions rotate_options;
    rotate_options.add(osgEarth::Util::EarthManipulator::OPTION_SCALE_X, 0.65);
    rotate_options.add(osgEarth::Util::EarthManipulator::OPTION_SCALE_Y, 0.65);
    camera_settings->bindMouse(
        osgEarth::Util::EarthManipulator::ACTION_ROTATE,
        osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON,
        0L,
        rotate_options);
    viewer.setCameraManipulator(manipulator.get());
    viewer.addEventHandler(new MouseSurfaceFocusHandler(
        manipulator.get(), map_node, google_tiles.get()));

    osgEarth::Viewpoint viewpoint(
        "start",
        options.longitude,
        options.latitude,
        options.altitude,
        options.heading,
        options.pitch,
        options.range);
    manipulator->setViewpoint(viewpoint, 0.0);

    std::cout
        << "Loading Cesium ion asset 2275207 at "
        << options.longitude << ", " << options.latitude << "\n"
        << "LOD: SSE=" << options.maximum_screen_space_error
        << ", keep parent tiles until children are ready\n"
        << "Camera: left=pan, right/middle=rotate, wheel=zoom"
        << " (mouse " << options.mouse_speed
        << ", wheel " << options.wheel_speed << ")\n"
        << "Close the window to exit.\n";

    const int result = viewer.run();

    // Stop traversals and release the tileset before shutting down Cesium's
    // shared async context.
    viewer.setSceneData(nullptr);
    map_node->getLayerNodeGroup()->removeChild(google_tiles.get());
    root->removeChildren(0, root->getNumChildren());
    google_tiles = nullptr;
    credits = nullptr;
    osgEarth::Cesium::shutdown();
    return result;
}

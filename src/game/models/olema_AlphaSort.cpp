#include "graphics/view.h"
#include "levels/level.h"
#include "models/model_queue.h"
#include "portals/portals.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"
#include "shading/projected_light.h"

// Sets the lights that a model had.
static inline void RS_queuedModelStart(const QueuedModel *model, LightList *lights, unsigned int light_numbers)
{
    if (model->light_set != 1)
        RS_lightSetUse(model->light_set);
    if (model->bump_scale != 1.0f)
        shading_state->bump_scale = model->bump_scale;
    if (model->light_numbers != light_numbers)
        RS_lightListUnpack(lights, model->light_numbers);
}

static inline void RS_queuedModelEnd(const QueuedModel *model, LightList *lights, unsigned int light_numbers)
{
    if (model->light_set != 1)
        RS_lightSetUse(1);
    if (model->bump_scale != 1.0f)
        shading_state->bump_scale = 1.0f;
    if (model->light_numbers != light_numbers)
        RS_lightListUnpack(lights, light_numbers);
}

// Draws the models that have waited for the end of the view, the farthest one first, each with the lights and the fog of when it was added.
void RS_modelQueueDraw()
{
    if (!model_queue_count)
        return;

    if (model_queue_count > 1) {
        if (model_queue_count == 2 && model_queue_distances[0] < model_queue_distances[1])
            RS_modelQueueSwap(0, 1);
        else if (model_queue_count > 2)
            RS_modelQueueSort(0, model_queue_count - 1);
    }

    RS_lightSetUse(1);
    shading_state->bump_scale = 1.0f;
    LightList *lights = RS_worldLightsGetList();
    unsigned int light_numbers = RS_lightListPack(lights);
    for (unsigned int i = 0; i < model_queue_count; i++) {
        QueuedModel *model = &model_queue[model_queue_order[i]];
        MiniInstance *instance;
        AnimState *animation;
        int old_fog_flags;
        if (model->is_mini) {
            instance = model->instance;
            Color old_color = instance->color;
            RS_queuedModelStart(model, lights, light_numbers);
            old_fog_flags = RS_layeredFogSetFlags(model->fog_flags);
            instance->color = model->color;
            RS_miniInstanceDraw(instance, model->matrix.matrix, model->is_second ? 1 : 0, model->flags | INSTANCE_FLAG_AT_ONCE, model->detail, 0);
            instance->color = old_color;
            RS_layeredFogSetFlags(old_fog_flags);
            RS_queuedModelEnd(model, lights, light_numbers);
        } else {
            animation = model->animation;
            RS_queuedModelStart(model, lights, light_numbers);
            old_fog_flags = RS_layeredFogSetFlags(model->fog_flags);
            RS_animDraw(animation, model->matrix.matrix, model->is_second ? 1 : 0, 0.0f, model->flags | INSTANCE_FLAG_AT_ONCE, model->shade,
                        model->detail, model->unlit_part, model->view, model->sphere, 0);
            RS_layeredFogSetFlags(old_fog_flags);
            RS_queuedModelEnd(model, lights, light_numbers);
        }
    }
}

// Sorts the models that wait for the end of the view, the farthest one first (quicksort).
void RS_modelQueueSort(int first, int last)
{
    if (first >= last)
        return;

    RS_swapQueued(first, (first + last) >> 1);
    int middle = first;
    for (int i = first + 1; i <= last; i++) {
        if (model_queue_distances[model_queue_order[i]] > model_queue_distances[model_queue_order[first]])
            RS_swapQueued(++middle, i);
    }
    RS_swapQueued(first, middle);
    RS_modelQueueSort(first, middle - 1);
    RS_modelQueueSort(middle + 1, last);
}

// Forgets the models that wait for the end of the view.
void RS_modelQueueClear()
{
    model_queue_count = 0;
}

// Lets a model wait for the end of the view, with all that its drawing depends on. When the queue is full it is not drawn at all.
void RS_modelQueueAdd(AnimState *animation, Matrix34 matrix, int is_second, int flags, int detail, float distance, int shade, float unlit_part,
    unsigned char view, Sphere *sphere)
{
    if (model_queue_count >= MAX_QUEUED_MODELS)
        return;

    unsigned short number = model_queue_count;

    model_queue_distances[number] = distance;
    model_queue_order[number] = model_queue_count;

    QueuedModel *model = &model_queue[number];
    model->animation = animation;
    model_queue_count++;
    model->flags = flags;
    model->matrix = *(MatrixValue *)matrix;
    model->is_second = is_second;
    model->is_mini = 0;
    model->detail = detail;
    model->shade = shade;
    model->unlit_part = unlit_part;
    model->view = view;
    model->sphere = sphere;
    model->light_set = current_light_set_bit;
    model->bump_scale = shading_state->bump_scale;
    model->fog_flags = current_layered_fog->flags;
    model->light_numbers = RS_lightListPack(RS_worldLightsGetList());
}

// Lets a mini instance wait for the end of the view, like RS_modelQueueAdd. Its distance is that of its middle.
void RS_modelQueueAddMini(MiniInstance *instance, Matrix34 matrix, int is_second, int flags, int detail)
{
    if (model_queue_count >= MAX_QUEUED_MODELS)
        return;

    float z = matrix[2][3]; // in the camera's space: what is in front of the camera is below 0
    unsigned short number = model_queue_count;

    model_queue_distances[number] = -z;
    model_queue_order[number] = model_queue_count;

    QueuedModel *model = &model_queue[number];
    model->instance = instance;
    model_queue_count++;
    model->flags = flags;
    model->matrix = *(MatrixValue *)matrix;
    model->is_second = is_second;
    model->is_mini = 1;
    model->detail = detail;
    model->sphere = 0;
    model->light_set = current_light_set_bit;
    model->bump_scale = shading_state->bump_scale;
    model->color = instance->color;
    model->fog_flags = current_layered_fog->flags;
    model->light_numbers = RS_lightListPack(RS_worldLightsGetList());
}

// Lets two of the models that wait for the end of the view change places.
void RS_modelQueueSwap(int a, int b)
{
    RS_swapQueued(a, b);
}

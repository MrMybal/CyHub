// Async function body for cy_tools_execute; executed inside CyHub by QuickJS-NG.
const matches = await tools.call('skills.search', {query: input.query});
const summaries = [];
for (const item of matches.items) {
    const guide = await tools.call('skills.get', {skill_id: item.id});
    summaries.push({id: guide.id, title: guide.title, characters: guide.content.length});
}
return summaries;
